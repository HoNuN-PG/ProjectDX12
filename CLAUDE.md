# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

DirectX 12 のサンプルエンジン（Windows / C++20 / MSVC v145 / x64 のみ）。  
ユーザーとのやり取りは日本語。

## レイアウト

- `ProjectDX12/ProjectDX12.sln` → プロジェクト本体は `ProjectDX12/ProjectDX12/`。シェーダーは `Shader/` 以下に用途別（`Common`/`Object`/`Grid`/`Shadow`/`DepthNormal`/`Deferred`/`Meshlet`/`Volume`/`Volume/Blur`）に置き、共通部は `#include "../Common/Common*.hlsl"` で読む
- 出力先は `ProjectDX12/game/`。Debug は `ProjectDX12D.exe`（`OutputFile` に `D` を付けているため MSB8012 警告が出るが既知）
- アセットとコンパイル済みシェーダーは `ProjectDX12/game/assets/`（`.cso` は `assets/shader/`）。コード中のパスは `../game/assets/...` なので、**作業ディレクトリはプロジェクトフォルダ（`ProjectDX12/ProjectDX12/`）で実行する**
- 依存：NuGet（`packages.config`：Assimp、DirectXTex/DirectXTK12）、同梱の `DirectXHeaders`（d3dx12）、`DirectXMesh`、`imgui`

## ビルド

```powershell
$msb = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
& $msb ProjectDX12.vcxproj /p:Configuration=Debug /p:Platform=x64 /m /nodeReuse:false /v:minimal /nologo
```

- `.hlsl` は MSBuild の FxCompile でビルド時に `.cso` へコンパイルされる（基本 SM5.0、AS/MS は 6.5）。新しいシェーダーは vcxproj に `FxCompile` として追加が必要（`.filters` も同名の `Shader\...` フィルターに入れる）。出力は `%(Filename).cso` なのでフォルダが違っても**ファイル名は重複させない**
- ウイルス対策（McAfee）が直前の exe をロックしてリンクに失敗することがある。その場合は `game/ProjectDX12D.exe` を別名（例 `ProjectDX12D.lockedN.exe`）にリネームしてからビルドする
- パイプで `Select-Object -First N` などを付けると MSBuild が途中で止まることがあるので、出力は変数に受けてから絞り込む
- 既存の警告（C4018/C4244/C4267/C4305/C4819）は多数ある。新しい警告を増やさないこと

## テスト／検証

自動テストは無い。検証は「Debug ビルドが通る」＋「exe を一定時間動かしてウィンドウを閉じ、D3D12 デバッグレイヤーの出力（`OutputDebugString`）がゼロ・終了コード 0」で行う。デバッグレイヤーはリークやバリア不整合をデバッグ出力に出すので、DBWIN をキャプチャして確認する。見た目の変化はこちらでは確認できないので、描画結果が変わり得る変更はユーザーに目視確認を依頼する。

## ソースの文字コード

**ソースは CP932（Shift_JIS）+ CRLF、BOM なし。** UTF-8 で保存すると日本語コメントが壊れる。編集はエンコーディングを保つ方法で行う（Git Bash の `perl` で cp932 デコード→置換→cp932 エンコードする等）。PowerShell 5.1 からネイティブコマンドに渡す引数ではダブルクォートが剥がれるので、perl スクリプトはファイルに書いて実行する。

## アーキテクチャ

### 起動とシーン
- `System/StartUp.cpp`：ウィンドウ作成 → `InitDirectX`（`System/DirectX.*`：デバイス・コマンドリスト・スワップチェーン・フェンス。`GetDevice()`/`GetCommandList()` などのグローバル関数）→ `Input` → `ImGUIImage`（シングルトン）→ `SceneManager` の順で初期化し、メインループで `Update`/`Draw`
- `SceneManager` は完全 static で、シーンの切り替えと `Update`/`Draw` の呼び出しだけを行う。`RenderingEngine` をグローバルに取得する方法は無く、必要なクラスには渡す（マテリアルは `Material::Description::pEngine`、描画コンポーネントは `Rendering(RenderingEngine&)` の引数、パスと Volume はメンバの `pEngine`）
- `SceneBase` が `RenderingEngine`（`unique_ptr`）と CBV/SRV ヒープを所有し、`GameObject` をレイヤー別に保持。具体的なシーンは `Scene/Scenes/SceneSandBoxDX12.cpp` で、マテリアル生成・パス／ボリューム追加・オブジェクト配置をここで行う

### GameObject / Component / Material
- `GameObject` は `Component` を持つ。描画は `RenderingComponent`（`Model`、`MeshletModel`、`primitive`/`sphere`/`plane`）が担い、メッシュごとのマテリアル一覧は `MaterialRegistry::SetupData` で渡す
- 毎フレーム `GameObject` が自分のマテリアルの **RenderingTiming と RenderingPassType** に応じて `RenderingEngine::AddRenderObject` で登録し、エンジンがタイミングごとに描画する
- `Material`（`Material/`）は `RootSignature` + `PipelineState` + 定数バッファ／テクスチャを持つ。1 マテリアルを複数オブジェクトで共有し、オブジェクトごとの値（WVP など）は「マテリアルインスタンス」番号で区別する。WVP 以外にインスタンスごとの値を持つ場合は `OnCreateMaterialInstance` で作る（例：`M_MSCulling` のメッシュレット数）
- マテリアルのサブクラスは `Initialize(Description)` で次の順に設定する
  1. `AddWVP`／`AddCBV`／`AddSRV`／`AddTextureSRV`／`AddMeshletSRV` でルートパラメータと、そこに渡すディスクリプタを同時に追加する（追加した順番がルートパラメータの番号）。独自の定数バッファは `TypedConstantBuffer<T>`、カメラ／ライト／シャドウは `CopyGlobalConstantBuffer(キー)` を使う（コピーは初期化時の 1 回だけ）
  2. `CreatePipelineDesc(desc)` で得た設定にシェーダーを指定し、`SetUp` を呼ぶ（この後にルートパラメータは追加できない）
- `Bind` は基底クラスで共通。描画のたびに変わる値があるときだけオーバーライドし、値の書き込みや `SetHandle` の後に `Material::Bind` を呼ぶ（例：`M_ShadowMapsBase` のカスケード、`M_Grid`）
- PSO 設定は `PipelineState::Description`。マテリアルは `CreatePipelineDesc` を使うが、パスや Volume には位置指定の集成体初期化が残っているので、フィールドの順番を変えると影響する。RT 数は `RenderTargetFormat` の要素数、フォーマットは `CreatePipelineDesc` が `GetPassFormat(Timing, PassType)` で描画先から取得する

### RenderingEngine の 1 フレーム（`System/Rendering/RenderingEngine.cpp` の `Draw`）
Shadow → OpaqueDepthNormal → AfterOpaqueDepthNormal（カスタムパス。複数可）→ Environment → Deferred（G バッファ→ライティング）→ Forward → TranslucentDepthNormal（未実装）→ オブジェクトのポストプロセス（Volume）→ Canvas → キャンバスのポストプロセス → MainTexture をバックバッファへコピー → ImGui のデバッグ表示

- **パス**（`System/Rendering/Pass/`）：オブジェクトの描画は `RenderingPass` の派生クラスが行い、エンジンは `FindPass` で登録先を探して順番に `Execute()` を呼ぶだけ
  - 固定パス（エンジンのメンバ。タイミングごとに 1 つで、PassType は見ない）：`ShadowPass`（3 カスケード、通常＋VSM）、`OpaqueDepthNormalPass`、`EnvironmentPass`、`DeferredPass`（G バッファ描画＋ライティング）、`ForwardPass`、`CanvasPass`
  - 追加パス：`AddRenderingPass<T>(timing, type)` で追加し、タイミングと PassType の組で区別する（例：AfterOpaqueDepthNormal の `CustomDepthNormalPass`）。どのタイミングで PassType を区別するかは `RenderingEngine::IsPassTypeUsed` で決まる
  - 共通処理：MainTexture に直接描くパスは `MainTexturePass`、深度と法線を描くパスは `DepthNormalPassBase` を継承する
  - 登録リストは `RenderingPass` が持ち、同じ `GameObject` は 1 つのパスに 1 フレーム 1 回だけ登録される。派生クラスは `Execute()` で `DrawObjects()` を呼び、最後に `ClearObjects()` を呼ぶ
- **グローバルリソース**：`RenderingResource`（`engine->GetResource()`）が、ディスクリプタヒープ・共有の深度バッファと、`GlobalResourceKey.h` のキーで参照する定数バッファ（カメラ／ライト／シャドウ）・テクスチャ（MainTexture・G バッファ）を管理する
- **デバッグ表示**：`RenderingDebugView` が途中結果（シャドウマップ・深度法線・G バッファ・カスタムパス）を ImGui で表示する
- **行列**：CPU 側は転置せずに持ち、定数バッファに書く直前で転置する。シェーダーは `mul(v, M)` で統一する
- **Volume**（`System/Rendering/Volume/`）：画面全体に掛ける処理。`Copy`（テクスチャ／バックバッファへのコピー）と `Gauss`（ブラー）はエンジンのメンバ、`Vignette` などのポストプロセスはシーンが `AddVolume<T>()` で追加。全画面四角形は `RenderingEngine` の `pScreen` が実体で、参照で渡して共有する
- **ステージング RT と SRV スロットの関係**：パスやグローバルテクスチャの実体は「ステージング」の `RenderTarget`。別ヒープから読むときは `RenderingResource::CopyTexture`（実際は `CopyDescriptorsSimple` によるディスクリプタのコピー）で `DescriptorHeap::Handle` の SRV スロットへ複製する。リソースは作り直されないので、コピーは初期化時に 1 回でよい。読むためだけに `RenderTarget` を新しく作らないこと（VRAM の無駄になる）
- `DescriptorHeap` は確保のみ（解放やフリーリストは無い）。ヒープのサイズは作成時に固定で、上限を超えると assert で止まる

## 作業上の約束
- コミットはユーザーが指示したときだけ。
    - ユーザーは IDE（Rider）で並行して編集・コミットすることがあるので、作業前に `git status` / `git log` で最新状態を確認し、ユーザーの未コミット変更があるファイルには触らない
- 周囲のコードのスタイル（`/// <summary>` コメント、タブインデント、日本語コメント）に合わせる
