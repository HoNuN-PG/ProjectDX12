#ifndef ___SCENE_BACE_H___
#define ___SCENE_BACE_H___

#include <array>
#include <list>
#include <memory>
#include <unordered_map>
#include <vector>
#include <Windows.h>

#include "System/GameObject/GameObject.h"
#include "System/Rendering/RenderingEngine.h"

class CameraBase;
class LightBase;

class SceneBase
{
public:

	enum Layer
	{
		Camera = 0,
		Environment,
		Opaque,
		OpaqueInstance,
		Translucent,
		TranslucentInstance,
		CANVAS,

		MAX_LAYER,
	};

public:

	SceneBase(){}
	virtual ~SceneBase() {};

	HRESULT InitBase();
	void UninitBase();
	void UpdateBase();
	void DrawBase();

	virtual HRESULT Init()	= 0;
	virtual void Uninit()	= 0;
	virtual void Update()	= 0;
	virtual void Draw()		= 0;

protected:

	/// <summary>
	/// 画面の描画（RenderingEngine以外で描画するシーンはオーバーライドする）
	/// </summary>
	virtual void Rendering();

	// レンダリングエンジン
public:

	RenderingEngine* GetRenderingEngine();

private:

	std::unique_ptr<RenderingEngine> pEngine;

	// カメラとライト（シーンが所有しレンダリングエンジンには参照を渡す）
public:

	std::shared_ptr<CameraBase> GetMainCamera() { return MainCamera; }
	std::shared_ptr<LightBase> GetLight() { return Light; }

private:

	void UpdateDebugCamera();

	std::shared_ptr<CameraBase> MainCamera;	// メインカメラ（カリングや影の基準）
	std::shared_ptr<CameraBase> DebugCamera; // 視錐台確認用のカメラ（Shiftを押している間はこちらで描画する）
	std::shared_ptr<LightBase> Light;

	
	// ゲームオブジェクト
public:

	template <typename T>
	std::shared_ptr<T> AddGameObject(Layer layer = Opaque)
	{
		std::shared_ptr<T> gameObject = std::make_shared<T>();
		GameObjects[layer].push_back(gameObject);
		GameObjects[layer].back()->InitBase(pEngine.get());
		return gameObject;
	}
	template <typename T>
	std::shared_ptr<T> GetGameObject()
	{
		for (auto& objectList : GameObjects)
		{
			for (const std::shared_ptr<GameObject>& object : objectList)
			{
				if (std::shared_ptr<T> o = std::dynamic_pointer_cast<T>(object))
				{
					return o;
				}
			}
		}
		return nullptr;
	}
	template <typename T>
	std::vector<std::shared_ptr<T>> GetGameObjects()
	{
		std::vector<std::shared_ptr<T>> objects;
		for (auto& objectList : GameObjects)
		{
			for (const std::shared_ptr<GameObject>& object : objectList)
			{
				if (std::shared_ptr<T> o = std::dynamic_pointer_cast<T>(object))
				{
					objects.push_back(o);
				}
			}
		}
		return objects;
	}

protected:

	std::array<std::list<std::shared_ptr<GameObject>>, MAX_LAYER> GameObjects;
	
	// シーンヒープ
public:

	DescriptorHeap* GetHeap() { return pHeap.get(); }

protected:

	std::unique_ptr<DescriptorHeap>	pHeap;
	static constexpr UINT SCENE_HEAP_SIZE = 256; // シーンヒープの最大数

};

#endif