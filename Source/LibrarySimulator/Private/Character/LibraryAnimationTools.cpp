// Copyright (c) 2026 Szymon Jurkowski. All Rights Reserved.
#include "Character/LibraryMeshTools.h"

#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "AnimGraphNode_ModifyBone.h"
#include "AnimGraphNode_RotationOffsetBlendSpace.h"
#include "Animation/AimOffsetBlendSpace.h"
#include "AnimGraphNode_Root.h"
#include "Character/LibraryLocomotionAnimInstance.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/UnrealType.h"
#endif

bool ULibraryMeshTools::AddBookAimToAnimBlueprint(UAnimBlueprint* Blueprint)
{
#if WITH_EDITOR
	if (!Blueprint || !Blueprint->ParentClass ||
		!Blueprint->ParentClass->IsChildOf(ULibraryLocomotionAnimInstance::StaticClass())) return false;
	TArray<UEdGraph*> Graphs;
	Blueprint->GetAllGraphs(Graphs);
	UEdGraph* Graph = nullptr;
	for (UEdGraph* Candidate : Graphs)
		if (Candidate && Candidate->Nodes.ContainsByPredicate([](const UEdGraphNode* Node)
			{ return Node && Node->IsA<UAnimGraphNode_Root>(); }))
		{
			Graph = Candidate;
			break;
		}
	if (!Graph) return false;
	UAnimGraphNode_Root* Root = nullptr;
	for (UEdGraphNode* Node : Graph->Nodes)
	{
		if (Node->IsA<UAnimGraphNode_ModifyBone>() && Node->NodeComment == TEXT("View pitch"))
			return true;
		if (auto* Candidate = Cast<UAnimGraphNode_Root>(Node)) Root = Candidate;
	}
	if (!Root) return false;
	UEdGraphPin* Result = Root->FindPin(TEXT("Result"));
	if (!Result || Result->LinkedTo.Num() != 1) return false;
	UEdGraphPin* Previous = Result->LinkedTo[0];
	Graph->Modify();
	Blueprint->Modify();
	auto* Aim = NewObject<UAnimGraphNode_ModifyBone>(Graph);
	Graph->AddNode(Aim, true, false);
	Aim->CreateNewGuid();
	Aim->PostPlacedNewNode();
	Aim->AllocateDefaultPins();
	Aim->Node.BoneToModify.BoneName = TEXT("spine_03");
	Aim->Node.RotationMode = BMM_Additive;
	Aim->Node.RotationSpace = BCS_ComponentSpace;
	Aim->Node.TranslationMode = BMM_Ignore;
	Aim->Node.ScaleMode = BMM_Ignore;
	Aim->Node.Alpha = 1.f;
	Aim->NodePosX = Root->NodePosX - 240;
	Aim->NodePosY = Root->NodePosY;
	Aim->NodeComment = TEXT("View pitch");
	auto* GetRotation = NewObject<UK2Node_VariableGet>(Graph);
	GetRotation->VariableReference.SetSelfMember(TEXT("AimSpineRotation"));
	Graph->AddNode(GetRotation, true, false);
	GetRotation->CreateNewGuid();
	GetRotation->PostPlacedNewNode();
	GetRotation->AllocateDefaultPins();
	GetRotation->NodePosX = Aim->NodePosX - 220;
	GetRotation->NodePosY = Aim->NodePosY + 180;
	const UEdGraphSchema* Schema = Graph->GetSchema();
	UEdGraphPin* Rotation = Aim->FindPin(TEXT("Rotation"));
	UEdGraphPin* Value = GetRotation->FindPin(TEXT("AimSpineRotation"));
	UEdGraphPin* PoseIn = Aim->FindPin(TEXT("ComponentPose"));
	UEdGraphPin* PoseOut = Aim->FindPin(TEXT("Pose"));
	if (!Rotation || !Value || !PoseIn || !PoseOut ||
		!Schema->TryCreateConnection(Value, Rotation) ||
		!Schema->TryCreateConnection(Previous, PoseIn) ||
		!Schema->TryCreateConnection(PoseOut, Result))
	{
		FBlueprintEditorUtils::RemoveNode(Blueprint, GetRotation);
		FBlueprintEditorUtils::RemoveNode(Blueprint, Aim);
		Schema->TryCreateConnection(Previous, Result);
		return false;
	}
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	return Blueprint->Status != BS_Error;
#else
	return false;
#endif
}

bool ULibraryMeshTools::ConnectBookAimOffset(UAnimBlueprint* Blueprint, UBlendSpace* AimOffset)
{
#if WITH_EDITOR
	if (!Blueprint || !Cast<UAimOffsetBlendSpace>(AimOffset)) return false;
	TArray<UEdGraph*> Graphs;
	Blueprint->GetAllGraphs(Graphs);
	UEdGraph* Graph = nullptr;
	UAnimGraphNode_Root* Root = nullptr;
	UAnimGraphNode_ModifyBone* OldAim = nullptr;
	for (UEdGraph* G : Graphs)
	{
		if (!G) continue;
		for (UEdGraphNode* N : G->Nodes)
		{
			if (N->NodeComment == TEXT("Book aim offset")) return true;
			if (N->NodeComment == TEXT("View pitch"))
				OldAim = Cast<UAnimGraphNode_ModifyBone>(N);
			if (auto* R = Cast<UAnimGraphNode_Root>(N)) { Root = R; Graph = G; }
		}
	}
	if (!Graph || !Root || !OldAim || OldAim->GetGraph() != Graph) return false;
	UEdGraphPin* Input = OldAim->FindPin(TEXT("ComponentPose"));
	if (!Input || Input->LinkedTo.Num() != 1) return false;
	UEdGraphNode* Conversion = Input->LinkedTo[0]->GetOwningNode();
	UEdGraphPin* Source = nullptr;
	for (UEdGraphPin* Pin : Conversion->Pins)
		if (Pin->Direction == EGPD_Input && Pin->LinkedTo.Num() == 1)
			Source = Pin->LinkedTo[0];
	if (!Source) return false;
	Graph->Modify();
	Blueprint->Modify();
	auto* Aim = NewObject<UAnimGraphNode_RotationOffsetBlendSpace>(Graph);
	Graph->AddNode(Aim, true, false);
	Aim->CreateNewGuid();
	Aim->PostPlacedNewNode();
	Aim->SetAnimationAsset(AimOffset);
	Aim->AllocateDefaultPins();
	Aim->NodeComment = TEXT("Book aim offset");
	Aim->NodePosX = Root->NodePosX - 240;
	Aim->NodePosY = Root->NodePosY;
	const UEdGraphSchema* Schema = Graph->GetSchema();
	auto AddGetter = [&](FName Name, int32 Y) -> UEdGraphPin*
	{
		auto* Get = NewObject<UK2Node_VariableGet>(Graph);
		Get->VariableReference.SetSelfMember(Name);
		Graph->AddNode(Get, true, false);
		Get->CreateNewGuid();
		Get->PostPlacedNewNode();
		Get->AllocateDefaultPins();
		Get->NodePosX = Aim->NodePosX - 220;
		Get->NodePosY = Y;
		return Get->FindPin(Name);
	};
	UEdGraphPin* Yaw = AddGetter(TEXT("AimYaw"), Aim->NodePosY + 140);
	UEdGraphPin* Pitch = AddGetter(TEXT("AimPitch"), Aim->NodePosY + 220);
	UEdGraphPin* Base = Aim->FindPin(TEXT("BasePose"));
	UEdGraphPin* X = Aim->FindPin(TEXT("X"));
	UEdGraphPin* Y = Aim->FindPin(TEXT("Y"));
	UEdGraphPin* Out = Aim->FindPin(TEXT("Pose"));
	UEdGraphPin* Result = Root->FindPin(TEXT("Result"));
	if (!Yaw || !Pitch || !Base || !X || !Y || !Out || !Result ||
		!Schema->TryCreateConnection(Yaw, X) || !Schema->TryCreateConnection(Pitch, Y) ||
		!Schema->TryCreateConnection(Source, Base) || !Schema->TryCreateConnection(Out, Result))
		return false;
	FBlueprintEditorUtils::RemoveNode(Blueprint, OldAim);
	FBlueprintEditorUtils::RemoveNode(Blueprint, Conversion);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	return Blueprint->Status != BS_Error;
#else
	return false;
#endif
}
