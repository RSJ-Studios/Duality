#pragma once

#include "CoreMinimal.h"
#include "DualityInputSetup.generated.h"

class UInputAction;
class UInputMappingContext;

/**
 * All player input actions plus their default PlayStation and keyboard/mouse keys.
 *
 * Phase 1 builds these in code so the sandbox works with no input assets.
 * TO CHANGE A KEY: edit DualityInputSetup.cpp (one line per key).
 * Later, these can move to Input Action assets for in-editor rebinding.
 */
USTRUCT()
struct FDualityInputActions
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<UInputMappingContext> Context;

	UPROPERTY() TObjectPtr<UInputAction> Move;
	UPROPERTY() TObjectPtr<UInputAction> Look;
	UPROPERTY() TObjectPtr<UInputAction> Jump;
	UPROPERTY() TObjectPtr<UInputAction> LightAttack;
	UPROPERTY() TObjectPtr<UInputAction> HeavyAttack;
	UPROPERTY() TObjectPtr<UInputAction> Magic;
	UPROPERTY() TObjectPtr<UInputAction> Dodge;
	UPROPERTY() TObjectPtr<UInputAction> Block;
	UPROPERTY() TObjectPtr<UInputAction> LockOn;
	UPROPERTY() TObjectPtr<UInputAction> CharacterMenu;

	/** Creates every action and maps the default keys. */
	void Create(UObject* Outer);
};
