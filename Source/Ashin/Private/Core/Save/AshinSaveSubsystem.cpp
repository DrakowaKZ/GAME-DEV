#include "Core/Save/AshinSaveSubsystem.h"

#include "AshinLog.h"
#include "Core/Progress/AshinProgressSubsystem.h"
#include "Core/Save/AshinTwinStore.h"
#include "Kismet/GameplayStatics.h"

// A named namespace: in a unity build unnamed ones clash with names in engine headers.
namespace AshinSaveSlots
{
	FString SlotName(int32 Slot)
	{
		return FString::Printf(TEXT("AshinSlot%d"), Slot);
	}
}

void UAshinSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Progress = Collection.InitializeDependency<UAshinProgressSubsystem>();
	Progress->OnFactAdded.AddDynamic(this, &UAshinSaveSubsystem::HandleProgressTag);
	Progress->OnCheckpointReached.AddDynamic(this, &UAshinSaveSubsystem::HandleProgressTag);
	Progress->OnSceneEntered.AddDynamic(this, &UAshinSaveSubsystem::HandleProgressTag);
}

void UAshinSaveSubsystem::Deinitialize()
{
	SaveNow();
	FTSTicker::RemoveTicker(PendingSave);
	Super::Deinitialize();
}

FAshinSlotInfo UAshinSaveSubsystem::GetSlotInfo(int32 Slot) const
{
	FAshinSlotInfo Info;
	UAshinCampaignSave* Save = nullptr;
	Info.State = ReadSlot(Slot, Save);
	if (Save)
	{
		Info.Scene = Save->Record.Campaign.Scene;
		Info.Checkpoint = Save->Record.Campaign.Checkpoint;
		Info.SavedAt = Save->SavedAt;
	}
	return Info;
}

int32 UAshinSaveSubsystem::GetLatestSlot() const
{
	int32 Latest = 0;
	FDateTime LatestTime(0);
	for (int32 Slot = 1; Slot <= SlotCount; ++Slot)
	{
		UAshinCampaignSave* Save = nullptr;
		ReadSlot(Slot, Save);
		if (Save && (Latest == 0 || Save->SavedAt > LatestTime))
		{
			Latest = Slot;
			LatestTime = Save->SavedAt;
		}
	}
	return Latest;
}

bool UAshinSaveSubsystem::StartNewCampaign(int32 Slot)
{
	UAshinCampaignSave* Existing = nullptr;
	if (!IsSlotNumber(Slot) || !SaveNow() || ReadSlot(Slot, Existing) != EAshinSlotState::Empty)
	{
		return false;
	}
	CurrentSlot = Slot;
	Record = FAshinCampaignRecord();
	EnterSession(/*bReplay=*/false);
	bDirty = true;
	SaveNow();
	return true;
}

bool UAshinSaveSubsystem::ContinueCampaign(int32 Slot)
{
	UAshinCampaignSave* Save = nullptr;
	if (!IsSlotNumber(Slot) || !SaveNow())
	{
		return false;
	}
	ReadSlot(Slot, Save);
	if (!Save)
	{
		return false;
	}
	CurrentSlot = Slot;
	Record = Save->Record;
	EnterSession(/*bReplay=*/false);
	return true;
}

bool UAshinSaveSubsystem::DeleteSlot(int32 Slot)
{
	if (!IsSlotNumber(Slot) || !FAshinTwinStore(Storage, AshinSaveSlots::SlotName(Slot)).Delete())
	{
		return false;
	}
	if (Slot == CurrentSlot)
	{
		CurrentSlot = 0;
		bDirty = false;
		Record = FAshinCampaignRecord();
		EnterSession(/*bReplay=*/false);
	}
	return true;
}

bool UAshinSaveSubsystem::CanReplay(const FString& Act) const
{
	return CurrentSlot != 0 && Record.CanReplay(Act);
}

bool UAshinSaveSubsystem::StartReplay(const FString& Act)
{
	if (!SaveNow() || !CanReplay(Act))
	{
		return false;
	}
	Record.BeginReplay(Act);
	EnterSession(/*bReplay=*/true);
	bDirty = true;
	SaveNow();
	return true;
}

bool UAshinSaveSubsystem::ResumeReplay()
{
	if (CurrentSlot == 0 || bReplaying || !Record.bReplayStarted || !SaveNow())
	{
		return false;
	}
	EnterSession(/*bReplay=*/true);
	return true;
}

bool UAshinSaveSubsystem::LeaveReplay()
{
	if (!bReplaying || !SaveNow())
	{
		return false;
	}
	EnterSession(/*bReplay=*/false);
	return true;
}

bool UAshinSaveSubsystem::IsCardOpen(FGameplayTag Card) const
{
	return Progress->HasFact(Card) || Record.Campaign.HasFact(Card);
}

bool UAshinSaveSubsystem::SaveNow()
{
	if (CurrentSlot == 0 || !bDirty)
	{
		return true;
	}
	if (bReplaying)
	{
		Record.CaptureReplay(Progress->GetSnapshot());
	}
	else
	{
		Record.CaptureCampaign(Progress->GetSnapshot());
	}
	const bool bWritten = WriteRecord();
	if (bWritten)
	{
		bDirty = false;
	}
	else
	{
		UE_LOG(LogAshin, Error, TEXT("Slot %d was not saved. The previous record is kept."), CurrentSlot);
	}
	OnSaveFinished.Broadcast(bWritten);
	return bWritten;
}

void UAshinSaveSubsystem::HandleProgressTag(FGameplayTag Tag)
{
	RequestSave();
}

bool UAshinSaveSubsystem::IsSlotNumber(int32 Slot) const
{
	return Slot >= 1 && Slot <= SlotCount;
}

EAshinSlotState UAshinSaveSubsystem::ReadSlot(int32 Slot, UAshinCampaignSave*& OutSave) const
{
	OutSave = nullptr;
	TArray<uint8> Payload;
	const EAshinStoreResult Result = FAshinTwinStore(Storage, AshinSaveSlots::SlotName(Slot)).Load(Payload);
	if (Result == EAshinStoreResult::Empty)
	{
		return EAshinSlotState::Empty;
	}
	if (Result == EAshinStoreResult::Unreadable)
	{
		return EAshinSlotState::Unreadable;
	}
	UAshinCampaignSave* Save = Cast<UAshinCampaignSave>(UGameplayStatics::LoadGameFromMemory(Payload));
	if (!Save || Save->Format < 1)
	{
		return EAshinSlotState::Unreadable;
	}
	if (Save->Format > UAshinCampaignSave::CurrentFormat)
	{
		return EAshinSlotState::NewerFormat;
	}
	OutSave = Save;
	return Result == EAshinStoreResult::LoadedFromOtherCopy ? EAshinSlotState::Recovered : EAshinSlotState::Ready;
}

bool UAshinSaveSubsystem::WriteRecord()
{
	UAshinCampaignSave* Save = NewObject<UAshinCampaignSave>(this);
	Save->Format = UAshinCampaignSave::CurrentFormat;
	Save->SavedAt = FDateTime::UtcNow();
	Save->Record = Record;

	TArray<uint8> Payload;
	return UGameplayStatics::SaveGameToMemory(Save, Payload)
		&& FAshinTwinStore(Storage, AshinSaveSlots::SlotName(CurrentSlot)).Save(Payload);
}

void UAshinSaveSubsystem::RequestSave()
{
	if (CurrentSlot == 0)
	{
		return;
	}
	bDirty = true;
	if (!PendingSave.IsValid())
	{
		PendingSave = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateUObject(this, &UAshinSaveSubsystem::FlushOnTick));
	}
}

bool UAshinSaveSubsystem::FlushOnTick(float DeltaTime)
{
	PendingSave.Reset();
	SaveNow();
	return false;
}

void UAshinSaveSubsystem::EnterSession(bool bReplay)
{
	bReplaying = bReplay;
	Progress->RestoreSnapshot(bReplay ? Record.Replay : Record.Campaign);
}
