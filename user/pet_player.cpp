#include "pch-il2cpp.h"
#include "pet_player.hpp"
#include "state.hpp"
#include "game.h"
#include "utility.h"

namespace PetPlayer {
    float OffsetX = 0.0f;
    float OffsetY = 0.0f;

    namespace {
        constexpr float PET_DELAY = 0.60f;
        Game::PlayerId targetPlayerId = Game::NoPlayerId;
        float elapsed = PET_DELAY;
        bool previousMoveable = true;
        bool changedMoveable = false;

        PlayerControl* GetLocalPlayer() {
            if (Game::pLocalPlayer == nullptr) return nullptr;
            return *Game::pLocalPlayer;
        }

        void SendPetRpc(PlayerControl* local, Vector2 playerPosition, Vector2 petPosition) {
            if (local == nullptr || local->fields.MyPhysics == nullptr || Game::pAmongUsClient == nullptr || *Game::pAmongUsClient == nullptr)
                return;

            auto physics = local->fields.MyPhysics;
            auto writer = InnerNetClient_StartRpcImmediately(
                (InnerNetClient*)(*Game::pAmongUsClient),
                physics->fields._.NetId,
                (uint8_t)RpcCalls__Enum::Pet,
                SendOption__Enum::Reliable,
                -1,
                nullptr
            );
            if (writer == nullptr) return;

            NetHelpers_WriteVector2(playerPosition, writer, nullptr);
            NetHelpers_WriteVector2(petPosition, writer, nullptr);
            InnerNetClient_FinishRpcImmediately((InnerNetClient*)(*Game::pAmongUsClient), writer, nullptr);
        }

        void SendCancelPetRpc(PlayerControl* local) {
            if (local == nullptr || local->fields.MyPhysics == nullptr || Game::pAmongUsClient == nullptr || *Game::pAmongUsClient == nullptr)
                return;

            auto writer = InnerNetClient_StartRpcImmediately(
                (InnerNetClient*)(*Game::pAmongUsClient),
                local->fields.MyPhysics->fields._.NetId,
                (uint8_t)RpcCalls__Enum::CancelPet,
                SendOption__Enum::Reliable,
                -1,
                nullptr
            );
            if (writer != nullptr)
                InnerNetClient_FinishRpcImmediately((InnerNetClient*)(*Game::pAmongUsClient), writer, nullptr);
        }
    }

    bool IsActiveFor(PlayerControl* target) {
        return target != nullptr && targetPlayerId != Game::NoPlayerId &&
            target->fields.PlayerId == targetPlayerId;
    }

    void Stop() {
        auto local = GetLocalPlayer();
        if (targetPlayerId == Game::NoPlayerId) return;

        targetPlayerId = Game::NoPlayerId;
        elapsed = PET_DELAY;

        if (local != nullptr) {
            if (local->fields.MyPhysics != nullptr)
                PlayerPhysics_CancelPet(local->fields.MyPhysics, nullptr);

            SendCancelPetRpc(local);

            if (changedMoveable)
                local->fields.moveable = previousMoveable;
        }

        changedMoveable = false;
    }

    void Toggle(PlayerControl* target) {
        auto local = GetLocalPlayer();
        if (target == nullptr || local == nullptr || target->fields.PlayerId == Game::NoPlayerId)
            return;

        if (IsActiveFor(target)) {
            Stop();
            return;
        }

        Stop();

        if (!(IsInGame() || IsInLobby()) || State.InMeeting || State.PanicMode || State.TempPanicMode ||
            local->fields.cosmetics == nullptr || local->fields.cosmetics->fields.currentPet == nullptr ||
            local->fields.MyPhysics == nullptr)
            return;

        targetPlayerId = target->fields.PlayerId;
        elapsed = PET_DELAY;

        if (target != local) {
            previousMoveable = local->fields.moveable;
            changedMoveable = true;
            local->fields.moveable = false;
        }
    }

    void Update(PlayerPhysics* physics) {
        auto local = GetLocalPlayer();
        if (targetPlayerId == Game::NoPlayerId || local == nullptr || physics == nullptr ||
            physics != local->fields.MyPhysics)
            return;

        auto localData = GetPlayerData(local);
        if (!(IsInGame() || IsInLobby()) || State.InMeeting || State.PanicMode || State.TempPanicMode ||
            localData == nullptr || localData->fields.IsDead || local->fields.inVent ||
            local->fields.cosmetics == nullptr || local->fields.cosmetics->fields.currentPet == nullptr) {
            Stop();
            return;
        }

        auto target = GetPlayerControlById(targetPlayerId);
        if (target == nullptr) {
            Stop();
            return;
        }

        auto targetData = GetPlayerData(target);
        if (targetData == nullptr || targetData->fields.Disconnected || targetData->fields.IsDead) {
            Stop();
            return;
        }

        elapsed += Time_get_deltaTime(nullptr);
        if (elapsed < PET_DELAY) return;
        elapsed = 0.0f;

        auto pet = local->fields.cosmetics->fields.currentPet;
        Vector2 targetPosition = PlayerControl_GetTruePosition(target, nullptr);
        Vector2 petPosition = targetPosition;
        petPosition.y -= pet->fields.yOffset * 2.0f;
        petPosition.x += OffsetX;
        petPosition.y += OffsetY;

        // Use the native game RPC so every client receives the petting event.
        // The remote PlayerPhysics handler is responsible for reproducing the
        // pet and hand animation on its own client.
        PlayerPhysics_RpcPet(
            local->fields.MyPhysics,
            PlayerControl_GetTruePosition(local, nullptr),
            petPosition,
            nullptr
        );
    }
}
