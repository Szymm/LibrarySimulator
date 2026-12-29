// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#include "Character/LibraryMeshTools.h"
#include "Engine/SkeletalMesh.h"

#if WITH_EDITOR
#include "MeshDescription.h"
#include "SkeletalMeshAttributes.h"
#endif

bool ULibraryMeshTools::KeepArmGeometry(USkeletalMesh* Mesh)
{
#if WITH_EDITOR
	if (!Mesh || !Mesh->GetName().EndsWith(TEXT("_Native"))) return false;
	const int32 NumLODs = Mesh->GetLODNum();
	for (int32 LOD = 0; LOD < NumLODs; ++LOD)
	{
		if (!Mesh->HasMeshDescription(LOD)) return false;
	}
	Mesh->Modify();
	for (int32 LOD = 0; LOD < NumLODs; ++LOD)
	{
		FMeshDescription* Description = Mesh->GetMeshDescription(LOD);
		FSkeletalMeshConstAttributes Attributes(*Description);
		if (!Attributes.HasBones()) return false;
		const auto Names = Attributes.GetBoneNames();
		const auto Parents = Attributes.GetBoneParentIndices();
		TArray<bool> ArmBones;
		ArmBones.Init(false, Attributes.GetNumBones());
		for (int32 Index = 0; Index < ArmBones.Num(); ++Index)
		{
			int32 Current = Index;
			while (Current != INDEX_NONE && ArmBones.IsValidIndex(Current))
			{
				const FName Name = Names[FBoneID(Current)];
				if (Name == TEXT("upperarm_l") || Name == TEXT("upperarm_r"))
				{
					ArmBones[Index] = true;
					break;
				}
				Current = Parents[FBoneID(Current)];
			}
		}
		const auto Weights = Attributes.GetVertexSkinWeights();
		TSet<FVertexID> ArmVertices;
		for (const FVertexID Vertex : Description->Vertices().GetElementIDs())
		{
			float ArmWeight = 0.f;
			for (const auto Weight : Weights.Get(Vertex))
			{
				const int32 Bone = Weight.GetBoneIndex();
				if (ArmBones.IsValidIndex(Bone) && ArmBones[Bone]) ArmWeight += Weight.GetWeight();
			}
			if (ArmWeight >= .55f) ArmVertices.Add(Vertex);
		}
		TArray<FPolygonID> Remove;
		for (const FPolygonID Polygon : Description->Polygons().GetElementIDs())
		{
			for (const FVertexID Vertex : Description->GetPolygonPerimeterVertices(Polygon))
			{
				if (!ArmVertices.Contains(Vertex)) { Remove.Add(Polygon); break; }
			}
		}
		if (Remove.Num() == Description->Polygons().Num()) return false;
		Description->DeletePolygons(Remove);
		FElementIDRemappings Remappings;
		Description->Compact(Remappings);
		if (!Mesh->CommitMeshDescription(LOD)) return false;
	}
	Mesh->Build();
	Mesh->PostEditChange();
	Mesh->MarkPackageDirty();
	return true;
#else
	return false;
#endif
}
