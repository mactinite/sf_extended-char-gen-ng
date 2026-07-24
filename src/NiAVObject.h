#pragma once

// Shims for facegen scene-graph pieces CommonLibSF (libxse) has not mapped yet.
// Everything the old fork shimmed that libxse now defines (NiNode, BSFadeNode,
// BGSModelNode, BSAnimationUpdateData, ...) comes from the lib instead.

#include "RE/B/BSFadeNode.h"

namespace RE
{
	template <class T>
	struct ECArray
	{
		std::uint32_t size;
		std::uint32_t capacity;
		T*            data;
	};

	class BSFaceGenAnimationData
	{
	public:
		virtual ~BSFaceGenAnimationData() = default;

		static constexpr size_t morphSize = 0x68;

		void*         unk08;
		void*         unk10;
		float         morphs[morphSize];
		float         morphs2[morphSize];
		void*         unk358;
		void*         unk360;
		void*         unk368;
		void*         unk370;
		float         unk378;
		uint32_t      unk37C;
		void*         unk380;
		void*         unk388;
		void*         unk390;
		void*         unk398;
		void*         unk3A0;
		BSFixedString animFaceArchetype;
		uint32_t      unk3B0;
		uint32_t      unk3B4;
		void*         facefx_actor;
		uint32_t      unk3C0;
		uint32_t      unk3C4;
		void*         unk3C8;
		void*         unk3D0;
		void*         unk3D8;
		void*         unk3E0;
		void*         unk3E8;
		BSFixedString morphNames[morphSize];  // These are sometimes missing
	};

	// only faceGenAnimData is ever read; NiNode base + matrix padded out
	class BSFaceGenNiNode
	{
	public:
		std::byte               _pad[0x180];
		BSFaceGenAnimationData* faceGenAnimData;  // 180
	};
	static_assert(offsetof(BSFaceGenNiNode, faceGenAnimData) == 0x180);

	class BGSFadeNode : public BSFadeNode
	{
	public:
		// facegen node array sits in BGSModelNode's not-yet-mapped region
		// (0x48 - the old CommonLibSF-era shim layout, still valid on 1.16.244)
		ECArray<BSFaceGenNiNode*>* facegenNodes() const
		{
			auto* mn = bgsModelNode.get();
			if (mn == nullptr) {
				return nullptr;
			}
			return reinterpret_cast<ECArray<BSFaceGenNiNode*>*>(
				reinterpret_cast<std::byte*>(mn) + 0x48);
		}
	};
}
