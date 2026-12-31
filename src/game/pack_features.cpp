// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"
#include "game/mission_generation_version.h"
#include "game/pack_compatibility.h"
#include "game/pack_contract.h"
#include "game/plot_scene_version.h"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <stdexcept>

namespace HackerElite {
namespace {

// Keep the feature names in version order so the index identifies the version.
constexpr auto plotSceneFeatures = std::to_array<std::string_view>({
    "plot-scene-v1",
    "plot-scene-v2",
    "plot-scene-v3",
    "plot-scene-v4",
    "plot-scene-v5",
    "plot-scene-v6",
    "plot-scene-v7",
    "plot-scene-v8",
    "plot-scene-v9",
    "plot-scene-v10",
    "plot-scene-v11",
    "plot-scene-v12",
    "plot-scene-v13",
    "plot-scene-v14",
    "plot-scene-v15",
    "plot-scene-v16",
    "plot-scene-v17",
    "plot-scene-v18",
    "plot-scene-v19",
    "plot-scene-v20",
    "plot-scene-v21",
    "plot-scene-v22",
    "plot-scene-v23",
    "plot-scene-v24",
    "plot-scene-v25",
    "plot-scene-v26",
    "plot-scene-v27",
    "plot-scene-v28",
    "plot-scene-v29",
    "plot-scene-v30",
    "plot-scene-v31",
    "plot-scene-v32",
    "plot-scene-v33",
    "plot-scene-v34",
    "plot-scene-v35",
    "plot-scene-v36",
    "plot-scene-v37",
    "plot-scene-v38",
    "plot-scene-v39",
    "plot-scene-v40",
    "plot-scene-v41",
});

constexpr auto gameFeatures = std::to_array<std::string_view>({
    "debug-log-v1",

    // Session and world initialization
    "authored-lan-opening-v1",
    "authored-main-server-security-v1",
    "fixed-gateway-opening-v1",
    "fixed-site-opening-v1",
    "fixed-world-opening-v1",
    "opening-fixed-services-v1",
    "opening-gateway-phase-v1",
    "gateway-locations-v1",
    "opening-localhost-v1",
    "initialized-computers-v3",
    "opening-company-name-pools-v1",
    "opening-delivery-v1",
    "opening-registration-v1",
    "opening-registration-flow-v1",
    "late-world-opening-v1",
    "opening-schedule-flow-v1",
    "opening-authored-events-flow-v1",
    "legacy-authored-opening-v1",
    "opening-schedule-selection-v1",
    "legacy-opening-eligibility-v1",
    "opening-event-inventory-v1",
    "legacy-opening-completion-v1",
    "legacy-opening-requests-v1",
    "opening-host-capabilities-v1",
    "opening-campaign-rule-v1",
    "legacy-campaign-initializer-v1",
    "world-schedule-facts-v1",
    "world-schedule-deadlines-v1",
    "world-schedule-stateless-v1",
    "world-schedule-stateless-v2",
    "world-schedule-stateless-v3",
    "world-schedule-stateless-v4",
    "world-schedule-stateless-v5",
    "world-schedule-stateless-v6",
    "world-schedule-stateless-v7",
    "world-schedule-stateless-v8",
    "world-schedule-stateless-v9",
    "world-schedule-stateless-v10",
    "world-schedule-stateless-v11",
    "world-schedule-seed-selection-v1",
    "world-schedule-seed-selection-v2",
    "world-schedule-seed-selection-v3",
    "world-schedule-seed-selection-v4",
    "world-schedule-seed-selection-v5",
    "world-scheduler-dispatch-v1",
    "world-scheduler-flow-rules-v1",
    "world-dispatch-update-v1",
    "dispatch-update-selection-v1",
    "world-dispatch-policy-v1",
    "connected-sweep-selection-v1",
    "disconnected-sweep-selection-v1",
    "opening-sweep-selection-v1",
    "world-queue-policy-v1",
    "queue-policy-selection-v1",
    "pack-opening-events-v1",
    "pack-event-notice-v1",
    "pack-event-notice-v2",
    "pack-event-cadence-v1",
    "pack-actor-account-effects-v1",
    "pack-company-stock-effects-v1",
    "pack-session-actions-v1",
    "opening-finalization-v1",
    "opening-actors-v1",
    "opening-missions-v1",
    "opening-mission-rules-v1",
    "new-session-world-v1",
    "restore-session-world-v1",
    "restore-world-repairs-v1",
    "opening-route-handoff-v1",
    "opening-public-connection-v1",
    "opening-public-route-v1",
    "opening-menu-update-v1",
    "ordered-fixed-locations-v1",
    "record-opening-v1",
    "record-database-opening-v1",
    "session-clock-v2",
    "session-initialize-v6",
    "session-finalization-v1",
    "world-placement-mask-v1",
    "session-start-date-v1",
    "session-opening-mode-v1",
    "session-world-warm-up-v1",
    "tutorial-progression-v6",
    "world-housekeeping-v1",
    "offer-expiry-rule-selector-v1",
    "offer-expiry-effects-v1",
    "pack-board-housekeeping-v1",
    "pack-board-housekeeping-v2",
    "legacy-board-housekeeping-v1",
    "offer-compatibility-rules-v1",
    "mission-generation-effects-v1",
    "pack-mission-offer-effects-v1",
    "pack-mission-offer-effects-v2",
    "legacy-mission-offer-flow-v1",
    "world-link-policy-v1",
    "world-population-v2",
    "world-population-v3",

    // Actors and companies
    "actor-connections-v1",
    "actor-history-preservation-v1",
    "actor-ratings-v1",
    "actor-world-v1",
    "company-access-terminal-v1",
    "company-admin-replacement-v1",
    "company-administrators-v2",
    "company-factory-v1",
    "company-growth-v1",
    "company-growth-effects-v1",
    "legacy-company-growth-flow-v1",
    "company-lan-creation-v1",
    "company-mainframe-creation-v1",
    "company-stock-v1",
    "company-world-v1",
    "computer-activity-v1",
    "computer-activity-v2",
    "computer-activity-v3",
    "computer-activity-v4",
    "computer-shutdown-order-v1",
    "computer-shutdown-order-v2",
    "computer-activity-order-v1",
    "computer-activity-log-fields-v1",
    "computer-activity-log-order-v1",
    "computer-activity-file-fields-v1",
    "computer-destruction-news-v1",
    "computer-revelation-v1",
    "incoming-mail-v1",
    "obituary-v1",
    "person-factory-v1",
    "person-legal-v1",
    "pack-person-legal-rule-v1",
    "person-legal-rule-selector-v1",
    "player-runtime-v1",
    "rating-change-v1",
    "recent-hacks-v1",
    "recent-hack-event-counters-v1",
    "recent-hack-rule-selector-v1",
    "security-reset-rule-selector-v1",
    "legacy-security-reset-flow-v1",
    "recent-hack-effects-v1",
    "legacy-recent-hack-flow-v1",
    "pack-recent-hack-effects-v1",
    "world-mail-v8",
    "world-mail-v9",
    "world-mail-v10",
    "world-mail-v11",
    "world-mail-v12",
    "world-mail-v13",
    "world-mail-v14",
    "world-mail-v15",
    "world-mail-v16",
    "world-mail-v17",
    "world-mail-v18",
    "world-mail-v19",
    "world-mail-v20",
    "world-mail-v21",

    // Banking, fines and records
    "academic-access-v1",
    "academic-record-v1",
    "bank-loan-interest-v3",
    "bank-loan-interest-opening-v1",
    "bank-loan-interest-staged-v1",
    "loan-interest-rule-selector-v1",
    "pack-loan-interest-rule-v1",
    "bank-loan-interest-notice-v1",
    "bank-loan-interest-sender-v1",
    "world-event-handlers-v1",
    "security-device-toggle-v1",
    "file-defrag-v1",
    "software-launch-v1",
    "software-lan-launch-v1",
    "trace-tracker-v1",
    "ip-addressing-flow-v1",
    "ip-probe-v1",
    "ip-probe-report-v1",
    "bank-loan-borrowing-v1",
    "bank-loan-borrowing-v2",
    "bank-loan-repayment-v1",
    "bank-loan-repayment-v2",
    "bank-loan-terms-v1",
    "bank-record-access-v1",
    "bank-robbery-v1",
    "bank-robbery-admission-v1",
    "bank-robbery-outcome-v1",
    "robbery-rating-effects-v1",
    "pack-robbery-outcome-rule-v1",
    "robbery-outcome-selector-v1",
    "bank-transfer-v1",
    "bank-transfer-access-v1",
    "caught-immediate-v2",
    "caught-legal-v1",
    "pack-caught-legal-rule-v1",
    "caught-response-v3",
    "criminal-edit-v1",
    "agent-rankings-v1",
    "criminal-arrest-v1",
    "criminal-record-v1",
    "criminal-world-v1",
    "financial-opening-v1",
    "financial-record-v1",
    "financial-record-agent-code-v1",
    "financial-record-bank-birth-v1",
    "financial-record-bank-index-v1",
    "financial-world-v1",
    "financial-world-v2",
    "fine-assignment-v1",
    "fine-expiry-v2",
    "fine-expiry-flow-v1",
    "legacy-fine-expiry-flow-v1",
    "fine-expiry-rule-selector-v1",
    "fine-expiry-effects-v1",
    "pack-fine-expiry-effects-v1",
    "pack-fine-followup-rule-v1",
    "fine-followup-rule-selector-v1",
    "fine-failure-v1",
    "fine-mission-v2",
    "fine-payment-v1",
    "membership-fee-v1",
    "membership-fee-notice-v1",
    "membership-fee-effects-v1",
    "legacy-actor-account-flow-v1",
    "player-balance-change-v1",
    "player-financial-v1",
    "public-bank-v1",
    "social-security-access-v1",
    "social-security-record-v1",

    // Ordinary missions and NPC operations
    "account-change-mission-v1",
    "all-deletion-generation-v1",
    "all-deletion-news-v1",
    "all-file-theft-v1",
    "all-theft-generation-v1",
    "file-delete-mission-v2",
    "file-delete-mission-v3",
    "file-mission-v1",
    "financial-mission-v2",
    "frame-user-mission-v1",
    "mission-board-v6",
    "board-contribution-selection-v1",
    "mission-contact-v2",
    "mission-contact-facts-v1",
    "mission-contact-facts-v2",
    "mission-deadline-v1",
    "deadline-compatibility-v1",
    "legacy-assignment-expiry-v1",
    "pack-mission-deadline-rule-v1",
    "mission-expiry-v1",
    "npc-connection-v1",
    "npc-connection-v2",
    "npc-mission-assignment-v1",
    "npc-mission-attempt-v1",
    "npc-attempt-effects-v1",
    "npc-attempt-rule-selector-v1",
    "pack-npc-attempt-effects-v1",
    "npc-mission-dispatch-v3",
    "npc-dispatch-effects-v1",
    "npc-dispatch-rule-selector-v1",
    "legacy-npc-dispatch-flow-v1",
    "pack-npc-dispatch-effects-v1",
    "record-change-mission-v1",
    "remove-computer-mission-v1",
    "remove-user-mission-v1",
    "starter-missions-v1",
    "trace-user-mission-v1",

    // Campaign
    "campaign-agent-home-effects-v1",
    "campaign-delivery-bank-v1",
    "campaign-infection-effects-v1",
    "campaign-infection-headlines-v1",
    "campaign-program-versions-v1",
    "campaign-state-v1",
    "campaign-state-text-v1",
    "campaign-version-report-v1",
    "campaign-winning-code-v1",
    "revelation-launch-v1",
    "revelation-dispatch-v1",
    "revelation-clock-v1",
    "campaign-deferred-v1",
    "campaign-task-routing-v1",
    "campaign-task-routing-v2",
    "faith-local-v1",
    "faith-target-v1",
    "plot-agent-name-snapshot-v1",
    "plot-companies-v1",
    "plot-opening-v1",
    "plot-opening-v2",
    "plot-opening-v3",
    "plot-opening-v4",
    "legacy-plot-opening-values-v1",
    "legacy-plot-opening-scene-v1",
    "plot-outbreak-v1",
    "plot-outbreak-v2",
    "plot-outbreak-release-v1",
    "plot-person-name-v1",
    "plot-program-v1",
    "plot-program-v2",
    "plot-program-v3",
    "plot-program-v4",
    "plot-program-v5",
    "plot-recovery-v1",
    "plot-recovery-v2",
    "plot-recovery-v3",
    "plot-recovery-v4",
    "plot-recovery-v5",
    "plot-recovery-v6",
    "plot-recovery-phase-policy-v1",
    "plot-reply-v1",
    "plot-reply-v2",
    "plot-reply-v3",
    "plot-reply-v4",
    "plot-reply-v5",
    "plot-reply-v6",
    "plot-reply-v7",
    "plot-reply-v8",
    "plot-reply-v9",
    "plot-reply-v10",
    "plot-reply-v11",
    "plot-reply-v12",
    "plot-reply-v13",
    "plot-reply-v14",
    "plot-reply-v15",
    "plot-reply-v16",
    "plot-reply-v17",
    "plot-reply-v18",
    "plot-reply-v19",
    "plot-reply-v20",
    "plot-reply-v21",
    "plot-reply-v22",
    "plot-reply-scope-v1",
    "plot-reply-objective-scope-v1",
    "legacy-delivery-claim-v1",
    "plot-scene-admission-v1",
    "pack-plot-admission-policy-v1",
    "plot-scene-agent-name-news-v1",
    "plot-scene-calendar-v1",
    "plot-scene-faith-v1",
    "plot-scene-effects-v1",
    "pack-plot-scene-rule-v1",
    "plot-scene-rule-selector-v1",
    "plot-scene-offline-delivery-v1",
    "plot-scene-repeatable-award-v1",
    "plot-scene-try-agent-file-v1",
    "plot-site-visit-v1",
    "plot-site-visit-v2",
    "legacy-plot-site-visit-v1",
    "plot-site-visit-fact-v1",
    "revelation-release-fact-v1",
    "legacy-campaign-faction-v1",
    "plot-tracer-install-v1",
    "plot-transmission-v1",
    "plot-transmission-v2",
    "plot-transmission-v3",
    "plot-transmission-v4",
    "protovision-completion-v2",
    "repeatable-program-delivery-v1",
    "repeatable-special-v1",
    "saved-agent-alias-v1",
    "saved-agent-home-v1",
    "saved-agent-home-v2",
    "special-assignment-contact-v1",
    "special-objectives-v1",

    // Services and gateway hardware
    "central-mainframe-v1",
    "file-server-v1",
    "gateway-catalogue-v1",
    "gateway-devices-v1",
    "gateway-replacement-select-v1",
    "gateway-device-identity-v1",
    "gateway-exchange-v1",
    "gateway-exchange-v2",
    "gateway-ready-notice-v1",
    "gateway-ready-effects-v1",
    "gateway-delivery-v1",
    "pack-gateway-delivery-rule-v1",
    "gateway-delivery-selector-v1",
    "gateway-install-effects-v1",
    "gateway-install-legacy-v1",
    "gateway-install-notice-v1",
    "gateway-order-notice-v1",
    "gateway-order-effects-v1",
    "gateway-order-legacy-v1",
    "gateway-removal-notice-v1",
    "gateway-legacy-notice-v1",
    "gateway-removal-admission-v1",
    "legacy-gateway-ready-effects-v1",
    "gateway-restore-v1",
    "gateway-revelation-v1",
    "gateway-seizure-v2",
    "gateway-seizure-effects-v1",
    "gateway-seizure-selector-v1",
    "legacy-seizure-effects-v1",
    "hardware-market-v1",
    "hardware-market-v2",
    "hardware-order-effects-v1",
    "hardware-warning-notice-v1",
    "hardware-install-notice-v1",
    "hardware-delivery-effects-v1",
    "hardware-delivery-v1",
    "hardware-delivery-refund-v1",
    "hardware-delivery-driver-v1",
    "hardware-default-driver-v1",
    "hardware-default-notice-v1",
    "pack-hardware-delivery-rule-v1",
    "hardware-delivery-selector-v1",
    "legacy-hardware-delivery-v1",
    "internal-services-v1",

    // Authentication and LAN access
    "firewall-disable-v1",
    "lan-discovery-admission-v1",
    "lan-target-admission-v1",
    "lan-tool-selection-v1",
    "lan-factory-v1",
    "lan-force-v1",
    "lan-force-flow-v1",
    "lan-isolation-v1",
    "lan-link-anchors-v1",
    "lan-locks-v1",
    "lan-arrival-v1",
    "lan-hop-v1",
    "lan-probe-v1",
    "lan-probe-v2",
    "lan-probe-flow-v1",
    "lan-pursuit-v1",
    "lan-radio-v1",
    "lan-scan-v1",
    "lan-scan-flow-v1",
    "lan-spoof-v1",
    "lan-spoof-flow-v1",
    "proxy-disable-v1",
    "security-offline-recovery-v1",
    "security-offline-recovery-v2",
    "security-offline-recovery-v3",
    "security-offline-recovery-v4",
    "security-reset-v3",
    "security-reset-effects-v1",
    "pack-security-reset-effects-v1",
    "voice-identification-v1",
    "voice-phone-v1",
    "world-authentication-v10",
    "world-security-v10",
    "world-security-v11",

    // Software and console operations
    "access-logs-v5",
    "access-logs-console-v1",
    "access-logs-file-row-v1",
    "agent-directory-launch-v1",
    "task-startup-v1",
    "agent-directory-projection-v1",
    "console-operations-v1",
    "console-program-feedback-v1",
    "decrypter-v1",
    "decrypter-flow-v1",
    "decypher-v1",
    "decypher-target-systems-v1",
    "decypher-window-flow-v1",
    "file-copier-v1",
    "file-copier-reselect-v2",
    "file-target-task-v1",
    "file-deleter-v1",
    "file-deleter-pickup-v2",
    "high-security-v3",
    "high-security-review-systems-v1",
    "log-deleter-v1",
    "log-modifier-v1",
    "log-tool-reselect-v1",
    "log-tool-reselect-v2",
    "log-target-task-v1",
    "log-trace-v2",
    "log-undeleter-v1",
    "password-breaker-v2",
    "security-bypass-v1",
    "software-market-v1",
    "software-market-quotes-v2",
    "software-market-price-v1",
    "task-cpu-policy-v1",
    "task-registry-policy-v1",
    "task-registry-policy-v2",
    "voice-transfer-v1",
    "voice-waveform-v1",
});

[[noreturn]] void fail(const std::string &context, const std::string &message) {
    throw std::runtime_error(context + ": " + message);
}

void requirePlotSceneGameplay(const std::set<std::string> &features, const std::string &context,
                              std::size_t first, std::size_t last) {
    for (std::size_t version = first; version <= last; ++version) {
        const auto feature = std::string(plotSceneFeatures[version - 1]);
        if (features.contains(feature))
            fail(context, feature + " requires behaviors-v1");
    }
}

bool supportsFeature(std::string_view feature) {
    return std::ranges::find(gameFeatures, feature) != gameFeatures.end() ||
           std::ranges::find(plotSceneFeatures, feature) != plotSceneFeatures.end() ||
           std::ranges::find(missionGenerationFeatures, feature) != missionGenerationFeatures.end();
}

void validatePrerequisites(const std::set<std::string> &features, const std::string &context) {
    const bool gameplay = features.contains("behaviors-v1");
    const auto requireGameplay = [&](std::initializer_list<const char *> orderedFeatures) {
        if (gameplay)
            return;
        for (const auto *feature : orderedFeatures)
            if (features.contains(feature))
                fail(context, std::string(feature) + " requires behaviors-v1");
    };
    requireGameplay({
        "mission-contact-v2",
        "mission-contact-facts-v1",
        "mission-contact-facts-v2",
        "mission-deadline-v1",
        "deadline-compatibility-v1",
        "legacy-assignment-expiry-v1",
        "legacy-mission-offer-flow-v1",
        "mission-expiry-v1",
        "offer-expiry-rule-selector-v1",
    });
    if (features.contains("pack-mission-deadline-rule-v1") &&
        (!features.contains("mission-deadline-v1") || !features.contains("world-event-handlers-v1")))
        fail(context, "pack-mission-deadline-rule-v1 requires mission-deadline-v1 and world-event-handlers-v1");
    if (features.contains("campaign-state-text-v1") && !(gameplay && features.contains("campaign-state-v1")))
        fail(context, "campaign-state-text-v1 requires behaviors-v1 and campaign-state-v1");
    if (features.contains("mission-generation-effects-v1") && (!gameplay || !missionGenerationVersion(features)))
        fail(context, "mission-generation-effects-v1 requires behaviors-v1 and a mission-generation feature");
    if (features.contains("pack-mission-offer-effects-v2") &&
        (!gameplay || !features.contains("world-event-handlers-v1")))
        fail(context, "pack-mission-offer-effects-v2 requires behaviors-v1 and world-event-handlers-v1");
    if (features.contains("npc-attempt-effects-v1") && !features.contains("npc-mission-attempt-v1"))
        fail(context, "npc-attempt-effects-v1 requires npc-mission-attempt-v1");
    if (features.contains("pack-npc-attempt-effects-v1") && !features.contains("npc-mission-attempt-v1"))
        fail(context, "pack-npc-attempt-effects-v1 requires npc-mission-attempt-v1");
    if (features.contains("npc-dispatch-effects-v1") && !features.contains("npc-mission-dispatch-v3"))
        fail(context, "npc-dispatch-effects-v1 requires npc-mission-dispatch-v3");
    if (features.contains("legacy-npc-dispatch-flow-v1") && !features.contains("npc-mission-dispatch-v3"))
        fail(context, "legacy-npc-dispatch-flow-v1 requires npc-mission-dispatch-v3");
    if (features.contains("pack-npc-dispatch-effects-v1") &&
        (!features.contains("npc-mission-dispatch-v3") || !features.contains("pack-event-cadence-v1")))
        fail(context, "pack-npc-dispatch-effects-v1 requires npc-mission-dispatch-v3 and pack-event-cadence-v1");
    if (features.contains("security-reset-effects-v1") && !features.contains("security-reset-v3"))
        fail(context, "security-reset-effects-v1 requires security-reset-v3");
    if (features.contains("legacy-security-reset-flow-v1") && !features.contains("security-reset-v3"))
        fail(context, "legacy-security-reset-flow-v1 requires security-reset-v3");
    if (features.contains("pack-security-reset-effects-v1") &&
        (!features.contains("security-reset-v3") || !features.contains("pack-event-cadence-v1")))
        fail(context, "pack-security-reset-effects-v1 requires security-reset-v3 and pack-event-cadence-v1");
    if (features.contains("offer-expiry-effects-v1") && !features.contains("mission-expiry-v1"))
        fail(context, "offer-expiry-effects-v1 requires mission-expiry-v1");
    if (features.contains("legacy-board-housekeeping-v1") && !features.contains("mission-expiry-v1"))
        fail(context, "legacy-board-housekeeping-v1 requires mission-expiry-v1");
    if (features.contains("pack-board-housekeeping-v2") &&
        (!features.contains("mission-expiry-v1") || !features.contains("world-event-handlers-v1")))
        fail(context, "pack-board-housekeeping-v2 requires mission-expiry-v1 and world-event-handlers-v1");
    if (features.contains("world-housekeeping-v1") && !features.contains("mission-expiry-v1"))
        fail(context, "world-housekeeping-v1 requires mission-expiry-v1");
    requireGameplay({
        "rating-change-v1",
        "caught-immediate-v2",
        "incoming-mail-v1",
        "actor-history-preservation-v1",
        "actor-connections-v1",
        "person-legal-v1",
        "pack-person-legal-rule-v1",
        "person-legal-rule-selector-v1",
        "actor-ratings-v1",
        "actor-world-v1",
        "player-financial-v1",
        "player-runtime-v1",
        "obituary-v1",
        "world-mail-v12",
        "world-mail-v11",
        "bank-robbery-v1",
        "bank-robbery-admission-v1",
        "bank-robbery-outcome-v1",
        "robbery-outcome-selector-v1",
        "fine-expiry-v2",
        "fine-failure-v1",
        "fine-payment-v1",
        "player-balance-change-v1",
        "fine-assignment-v1",
        "fine-mission-v2",
        "caught-response-v3",
        "caught-legal-v1",
        "pack-caught-legal-rule-v1",
        "gateway-seizure-v2",
        "gateway-seizure-effects-v1",
        "gateway-seizure-selector-v1",
        "legacy-seizure-effects-v1",
    });
    if (!gameplay) {
        for (const auto feature : missionGenerationFeatures) {
            if (feature != "mission-generation-v25" && features.contains(std::string(feature)))
                fail(context, std::string(feature) + " requires behaviors-v1");
        }
    }
    requireGameplay({
        "all-theft-generation-v1",
        "all-deletion-generation-v1",
        "computer-destruction-news-v1",
        "security-offline-recovery-v1",
        "security-offline-recovery-v2",
        "security-offline-recovery-v3",
        "security-offline-recovery-v4",
        "all-deletion-news-v1",
        "file-server-v1",
        "lan-factory-v1",
    });
    if (features.contains("lan-link-anchors-v1") && !features.contains("lan-factory-v1"))
        fail(context, "lan-link-anchors-v1 requires lan-factory-v1");
    requireGameplay({"authored-lan-opening-v1"});
    if (features.contains("authored-main-server-security-v1") && !features.contains("authored-lan-opening-v1"))
        fail(context, "authored-main-server-security-v1 requires authored-lan-opening-v1");
    requireGameplay({"plot-companies-v1"});
    const auto sceneVersion = plotSceneVersion(features);
    const bool sceneVersion41 = features.contains("plot-scene-v41");
    if (features.contains("campaign-agent-home-effects-v1") && (!gameplay || sceneVersion < 32))
        fail(context, "campaign-agent-home-effects-v1 requires behaviors-v1 and plot-scene-v32 or later");
    if (features.contains("repeatable-special-v1") &&
        (!gameplay || (!features.contains("plot-reply-v22") && !sceneVersion41)))
        fail(context, "repeatable-special-v1 requires behaviors-v1 and plot-reply-v22 or plot-scene-v41");
    if (features.contains("repeatable-program-delivery-v1") && (!gameplay || sceneVersion < 35))
        fail(context, "repeatable-program-delivery-v1 requires behaviors-v1 and plot-scene-v35 or later");
    requireGameplay({"plot-opening-v1", "legacy-plot-opening-values-v1", "legacy-plot-opening-scene-v1",
                     "pack-plot-admission-policy-v1", "legacy-plot-site-visit-v1", "plot-site-visit-fact-v1",
                     "legacy-campaign-faction-v1", "revelation-release-fact-v1"});
    if (features.contains("campaign-version-report-v1") && (!gameplay || sceneVersion < 34))
        fail(context, "campaign-version-report-v1 requires behaviors-v1 and plot-scene-v34 or later");
    if ((features.contains("special-objectives-v1") || features.contains("protovision-completion-v2")) && !gameplay)
        fail(context, "Campaign objective features require behaviors-v1");
    requireGameplay({"campaign-winning-code-v1", "campaign-program-versions-v1"});
    if (features.contains("plot-opening-v4") && !features.contains("campaign-program-versions-v1"))
        fail(context, "plot-opening-v4 requires campaign-program-versions-v1");
    if ((features.contains("plot-opening-v2") || features.contains("plot-opening-v3") || features.contains("plot-opening-v4")) &&
        !(gameplay && features.contains("campaign-state-v1")))
        fail(context, "Pack-owned plot opening requires behaviors-v1 and campaign-state-v1");
    if (!gameplay) {
        requirePlotSceneGameplay(features, context, 1, 20);
        requirePlotSceneGameplay(features, context, 39, 41);
    }
    const bool selectsPlotSceneRule = features.contains("pack-plot-scene-rule-v1");
    if (features.contains("plot-scene-effects-v1") && (!gameplay || (!selectsPlotSceneRule && sceneVersion == 0)))
        fail(context, "plot-scene-effects-v1 requires behaviors-v1 and a plot-scene feature");
    if (selectsPlotSceneRule &&
        (!features.contains("plot-scene-effects-v1") || !features.contains("world-event-handlers-v1")))
        fail(context, "pack-plot-scene-rule-v1 requires plot-scene-effects-v1 and world-event-handlers-v1");
    if (features.contains("plot-scene-faith-v1") && !sceneVersion41)
        fail(context, "plot-scene-faith-v1 requires plot-scene-v41");
    if (features.contains("plot-scene-try-agent-file-v1") && !sceneVersion41)
        fail(context, "plot-scene-try-agent-file-v1 requires plot-scene-v41");
    if (features.contains("plot-scene-repeatable-award-v1") && !sceneVersion41)
        fail(context, "plot-scene-repeatable-award-v1 requires plot-scene-v41");
    if (features.contains("plot-scene-calendar-v1") && !sceneVersion41)
        fail(context, "plot-scene-calendar-v1 requires plot-scene-v41");
    if (features.contains("plot-scene-agent-name-news-v1") && !sceneVersion41)
        fail(context, "plot-scene-agent-name-news-v1 requires plot-scene-v41");
    if (features.contains("plot-agent-name-snapshot-v1") && !features.contains("plot-scene-agent-name-news-v1"))
        fail(context, "plot-agent-name-snapshot-v1 requires plot-scene-agent-name-news-v1");
    if (features.contains("saved-agent-alias-v1") && !features.contains("plot-agent-name-snapshot-v1"))
        fail(context, "saved-agent-alias-v1 requires plot-agent-name-snapshot-v1");
    if (features.contains("plot-person-name-v1") &&
        !sceneVersion41 && !features.contains("plot-reply-v22"))
        fail(context, "plot-person-name-v1 requires plot-scene-v41 or plot-reply-v22");
    if (features.contains("saved-agent-home-v1") &&
        !(features.contains("plot-agent-name-snapshot-v1") && features.contains("campaign-agent-home-effects-v1")))
        fail(context, "saved-agent-home-v1 requires saved Agent names and Agent home closure effects");
    if (features.contains("saved-agent-home-v2") && !features.contains("saved-agent-home-v1"))
        fail(context, "saved-agent-home-v2 requires saved-agent-home-v1");
    if (features.contains("special-assignment-contact-v1") &&
        !sceneVersion41 && !features.contains("plot-recovery-v6"))
        fail(context, "special-assignment-contact-v1 requires plot-scene-v41 or plot-recovery-v6");
    if (features.contains("plot-scene-offline-delivery-v1") && !sceneVersion41)
        fail(context, "plot-scene-offline-delivery-v1 requires plot-scene-v41");
    const bool plotProgramLaunch = features.contains("plot-program-v4") || features.contains("plot-program-v5");
    if (features.contains("campaign-infection-headlines-v1") && !plotProgramLaunch && !sceneVersion41)
        fail(context, "campaign-infection-headlines-v1 requires plot-program-v4 or later, or plot-scene-v41");
    if (!gameplay)
        requirePlotSceneGameplay(features, context, 21, 23);
    requireGameplay({
        "plot-reply-v1",
        "plot-reply-v2",
        "plot-reply-v3",
        "plot-reply-v4",
        "plot-reply-v5",
        "plot-reply-v6",
        "plot-reply-v7",
        "plot-reply-v8",
        "plot-reply-v9",
        "plot-reply-v19",
        "plot-reply-v20",
        "plot-reply-v21",
        "plot-reply-v22",
        "plot-reply-scope-v1",
        "plot-reply-objective-scope-v1",
        "legacy-delivery-claim-v1",
        "plot-reply-v10",
        "plot-reply-v11",
        "plot-reply-v12",
        "plot-recovery-v1",
        "plot-recovery-v2",
        "plot-recovery-v3",
        "plot-recovery-v4",
        "plot-recovery-v5",
        "plot-recovery-v6",
        "plot-recovery-phase-policy-v1",
    });
    if (features.contains("plot-outbreak-release-v1") && !features.contains("plot-outbreak-v2"))
        fail(context, "plot-outbreak-release-v1 requires plot-outbreak-v2");
    if (features.contains("plot-outbreak-v2") && !(gameplay && features.contains("campaign-state-v1")))
        fail(context, "plot-outbreak-v2 requires behaviors-v1 and campaign-state-v1");
    requireGameplay({
        "plot-transmission-v1",
        "plot-outbreak-v1",
        "plot-program-v1",
        "plot-program-v2",
        "plot-program-v3",
        "plot-program-v4",
        "plot-program-v5",
    });
    if (features.contains("plot-tracer-install-v1") && !plotProgramLaunch)
        fail(context, "plot-tracer-install-v1 requires plot-program-v4 or later");
    requireGameplay({
        "plot-transmission-v2",
        "plot-transmission-v3",
        "plot-transmission-v4",
        "central-mainframe-v1",
        "internal-services-v1",
        "public-bank-v1",
        "computer-revelation-v1",
        "company-world-v1",
    });
    for (const auto feature : {"company-mainframe-creation-v1", "company-lan-creation-v1", "company-access-terminal-v1"})
        if (features.contains(feature) && !features.contains("company-world-v1") &&
            !features.contains("financial-world-v1") && !features.contains("financial-world-v2"))
            fail(context, std::string(feature) + " requires company-world-v1 or a financial-world feature");
    requireGameplay({"debug-log-v1", "opening-registration-v1", "opening-registration-flow-v1",
                     "opening-route-handoff-v1", "opening-menu-update-v1", "opening-public-connection-v1",
                     "late-world-opening-v1", "opening-schedule-flow-v1", "opening-authored-events-flow-v1",
                     "legacy-authored-opening-v1", "opening-schedule-selection-v1", "legacy-opening-eligibility-v1",
                     "opening-event-inventory-v1", "legacy-opening-completion-v1", "legacy-campaign-initializer-v1",
                     "legacy-opening-requests-v1", "opening-host-capabilities-v1", "world-schedule-facts-v1",
                     "session-finalization-v1", "world-placement-mask-v1",
                     "world-schedule-stateless-v9", "world-schedule-stateless-v10", "world-schedule-stateless-v11",
                     "world-schedule-seed-selection-v1",
                     "world-schedule-seed-selection-v2", "world-schedule-seed-selection-v3",
                     "world-schedule-seed-selection-v4", "world-schedule-seed-selection-v5",
                     "opening-finalization-v1",
                     "opening-actors-v1", "opening-missions-v1", "new-session-world-v1",
                     "restore-session-world-v1", "restore-world-repairs-v1",
                     "world-scheduler-dispatch-v1", "world-scheduler-flow-rules-v1",
                     "connected-sweep-selection-v1", "disconnected-sweep-selection-v1", "opening-sweep-selection-v1",
                     "world-dispatch-update-v1", "dispatch-update-selection-v1",
                     "world-dispatch-policy-v1", "world-queue-policy-v1", "queue-policy-selection-v1",
                     "pack-opening-events-v1", "pack-event-notice-v1", "pack-event-notice-v2", "pack-event-cadence-v1",
                     "pack-session-actions-v1", "hardware-warning-notice-v1", "hardware-install-notice-v1"});
    if (features.contains("hardware-delivery-effects-v1") &&
        (!features.contains("hardware-warning-notice-v1") || !features.contains("hardware-install-notice-v1")))
        fail(context, "hardware-delivery-effects-v1 requires both hardware notice features");
    if (features.contains("pack-hardware-delivery-rule-v1") &&
        (!features.contains("hardware-delivery-effects-v1") || !features.contains("world-event-handlers-v1")))
        fail(context, "pack-hardware-delivery-rule-v1 requires hardware-delivery-effects-v1 and world-event-handlers-v1");
    if (features.contains("opening-authored-events-flow-v1") && !features.contains("opening-schedule-flow-v1"))
        fail(context, "opening-authored-events-flow-v1 requires opening-schedule-flow-v1");
    if (features.contains("opening-campaign-rule-v1") && !features.contains("opening-schedule-flow-v1"))
        fail(context, "opening-campaign-rule-v1 requires opening-schedule-flow-v1");
    if (features.contains("opening-mission-rules-v1") && !features.contains("opening-missions-v1"))
        fail(context, "opening-mission-rules-v1 requires opening-missions-v1");
    requireGameplay({"hardware-delivery-v1", "hardware-delivery-selector-v1", "legacy-hardware-delivery-v1"});
    if (features.contains("world-schedule-deadlines-v1") && !features.contains("world-schedule-facts-v1"))
        fail(context, "world-schedule-deadlines-v1 requires world-schedule-facts-v1");
    if (features.contains("world-schedule-stateless-v1") && !features.contains("world-schedule-deadlines-v1"))
        fail(context, "world-schedule-stateless-v1 requires world-schedule-deadlines-v1");
    if (features.contains("world-schedule-stateless-v2") && !features.contains("world-schedule-stateless-v1"))
        fail(context, "world-schedule-stateless-v2 requires world-schedule-stateless-v1");
    if (features.contains("world-schedule-stateless-v3") && !features.contains("world-schedule-stateless-v2"))
        fail(context, "world-schedule-stateless-v3 requires world-schedule-stateless-v2");
    if (features.contains("world-schedule-stateless-v4") && !features.contains("world-schedule-stateless-v3"))
        fail(context, "world-schedule-stateless-v4 requires world-schedule-stateless-v3");
    if (features.contains("world-schedule-stateless-v5") && !features.contains("world-schedule-stateless-v4"))
        fail(context, "world-schedule-stateless-v5 requires world-schedule-stateless-v4");
    if (features.contains("world-schedule-stateless-v6") && !features.contains("world-schedule-stateless-v5"))
        fail(context, "world-schedule-stateless-v6 requires world-schedule-stateless-v5");
    if (features.contains("world-schedule-stateless-v7") && !features.contains("world-schedule-stateless-v6"))
        fail(context, "world-schedule-stateless-v7 requires world-schedule-stateless-v6");
    if (features.contains("world-schedule-stateless-v8") && !features.contains("world-schedule-stateless-v7"))
        fail(context, "world-schedule-stateless-v8 requires world-schedule-stateless-v7");
    if (features.contains("opening-delivery-v1") && !features.contains("session-initialize-v6"))
        fail(context, "opening-delivery-v1 requires session-initialize-v6");
    if (features.contains("fine-expiry-flow-v1") &&
        (!features.contains("fine-expiry-v2") || !features.contains("fine-failure-v1")))
        fail(context, "fine-expiry-flow-v1 requires fine-expiry-v2 and fine-failure-v1");
    if (features.contains("legacy-fine-expiry-flow-v1") &&
        (!features.contains("fine-expiry-v2") || !features.contains("fine-failure-v1")))
        fail(context, "legacy-fine-expiry-flow-v1 requires fine-expiry-v2 and fine-failure-v1");
    if (features.contains("fine-expiry-effects-v1") && !features.contains("fine-expiry-v2"))
        fail(context, "fine-expiry-effects-v1 requires fine-expiry-v2");
    if (features.contains("pack-fine-expiry-effects-v1") &&
        (!features.contains("fine-expiry-v2") || !features.contains("pack-event-cadence-v1")))
        fail(context, "pack-fine-expiry-effects-v1 requires fine-expiry-v2 and pack-event-cadence-v1");
    if (features.contains("pack-fine-followup-rule-v1") &&
        (!features.contains("pack-fine-expiry-effects-v1") || !features.contains("fine-failure-v1")))
        fail(context, "pack-fine-followup-rule-v1 requires pack-fine-expiry-effects-v1 and fine-failure-v1");
    if (features.contains("robbery-rating-effects-v1") && !features.contains("bank-robbery-outcome-v1"))
        fail(context, "robbery-rating-effects-v1 requires bank-robbery-outcome-v1");
    if (features.contains("pack-robbery-outcome-rule-v1") &&
        (!features.contains("bank-robbery-outcome-v1") || !features.contains("world-event-handlers-v1")))
        fail(context, "pack-robbery-outcome-rule-v1 requires bank-robbery-outcome-v1 and world-event-handlers-v1");
    if (features.contains("pack-person-legal-rule-v1") && !features.contains("person-legal-v1"))
        fail(context, "pack-person-legal-rule-v1 requires person-legal-v1");
    if (features.contains("pack-caught-legal-rule-v1") && !features.contains("caught-legal-v1"))
        fail(context, "pack-caught-legal-rule-v1 requires caught-legal-v1");
    if (features.contains("recent-hack-effects-v1") && !features.contains("recent-hacks-v1"))
        fail(context, "recent-hack-effects-v1 requires recent-hacks-v1");
    if (features.contains("legacy-recent-hack-flow-v1") && !features.contains("recent-hacks-v1"))
        fail(context, "legacy-recent-hack-flow-v1 requires recent-hacks-v1");
    if (features.contains("pack-recent-hack-effects-v1") &&
        (!features.contains("recent-hacks-v1") || !features.contains("pack-event-cadence-v1")))
        fail(context, "pack-recent-hack-effects-v1 requires recent-hacks-v1 and pack-event-cadence-v1");
    if (features.contains("recent-hack-event-counters-v1") && !features.contains("recent-hacks-v1"))
        fail(context, "recent-hack-event-counters-v1 requires recent-hacks-v1");
    if (features.contains("pack-loan-interest-rule-v1") && !features.contains("bank-loan-interest-staged-v1"))
        fail(context, "pack-loan-interest-rule-v1 requires bank-loan-interest-staged-v1");
    if (features.contains("bank-loan-interest-staged-v1") && !features.contains("bank-loan-interest-v3"))
        fail(context, "bank-loan-interest-staged-v1 requires bank-loan-interest-v3");
    if (features.contains("bank-loan-interest-notice-v1") && !features.contains("bank-loan-interest-v3"))
        fail(context, "bank-loan-interest-notice-v1 requires bank-loan-interest-v3");
    if (features.contains("bank-loan-interest-sender-v1") && !features.contains("bank-loan-interest-notice-v1"))
        fail(context, "bank-loan-interest-sender-v1 requires bank-loan-interest-notice-v1");
    requireGameplay({
        "gateway-locations-v1",
        "opening-localhost-v1",
        "session-initialize-v6",
        "bank-loan-interest-v3",
        "bank-loan-interest-opening-v1",
        "world-mail-v14",
        "remove-computer-mission-v1",
    });
    if ((features.contains("world-mail-v16") || features.contains("world-mail-v17") || features.contains("world-mail-v18") ||
         features.contains("world-mail-v19") || features.contains("world-mail-v20") || features.contains("world-mail-v21") ||
         features.contains("remove-user-mission-v1") || features.contains("frame-user-mission-v1")) && !gameplay) fail(context, "Mission mail features require behaviors-v1");
    requireGameplay({
        "world-mail-v15",
        "trace-user-mission-v1",
        "account-change-mission-v1",
        "npc-connection-v1",
        "npc-connection-v2",
        "npc-mission-attempt-v1",
        "npc-mission-assignment-v1",
        "npc-mission-dispatch-v3",
        "log-trace-v2",
        "bank-transfer-v1",
        "bank-transfer-access-v1",
        "software-launch-v1",
        "software-lan-launch-v1",
        "trace-tracker-v1",
        "ip-addressing-flow-v1",
        "ip-probe-v1",
        "ip-probe-report-v1",
        "file-defrag-v1",
        "security-device-toggle-v1",
    });
    if (features.contains("software-lan-launch-v1") && !features.contains("software-launch-v1"))
        fail(context, "software-lan-launch-v1 requires software-launch-v1");
    if ((features.contains("bank-loan-borrowing-v1") || features.contains("bank-loan-borrowing-v2")) && !gameplay)
        fail(context, "bank loan borrowing requires behaviors-v1");
    if ((features.contains("bank-loan-repayment-v1") || features.contains("bank-loan-repayment-v2")) && !gameplay)
        fail(context, "bank loan repayment requires behaviors-v1");
    requireGameplay({
        "bank-loan-terms-v1",
        "world-authentication-v10",
        "world-security-v10",
        "world-security-v11",
        "record-change-mission-v1",
        "academic-access-v1",
        "bank-record-access-v1",
        "social-security-access-v1",
        "world-population-v2",
        "world-population-v3",
        "academic-record-v1",
        "social-security-record-v1",
        "criminal-record-v1",
        "high-security-v3",
        "high-security-review-systems-v1",
        "criminal-world-v1",
        "console-operations-v1",
        "console-program-feedback-v1",
        "access-logs-console-v1",
    });
    if (features.contains("access-logs-file-row-v1") && !features.contains("access-logs-v5"))
        fail(context, "access-logs-file-row-v1 requires access-logs-v5");
    requireGameplay({
        "access-logs-v5",
        "log-undeleter-v1",
        "log-modifier-v1",
        "log-deleter-v1",
        "log-tool-reselect-v1",
        "log-tool-reselect-v2",
        "log-target-task-v1",
        "financial-world-v1",
        "financial-world-v2",
        "financial-opening-v1",
        "opening-company-name-pools-v1",
        "record-opening-v1",
        "fixed-world-opening-v1",
    });
    if (features.contains("record-database-opening-v1") && !features.contains("record-opening-v1"))
        fail(context, "record-database-opening-v1 requires record-opening-v1");
    if (features.contains("opening-fixed-services-v1") &&
        (!features.contains("fixed-world-opening-v1") || !features.contains("record-opening-v1")))
        fail(context, "opening-fixed-services-v1 requires fixed-world-opening-v1 and record-opening-v1");
    if (features.contains("opening-public-route-v1") && !features.contains("opening-fixed-services-v1"))
        fail(context, "opening-public-route-v1 requires opening-fixed-services-v1");
    if (features.contains("opening-gateway-phase-v1") && !features.contains("opening-fixed-services-v1"))
        fail(context, "opening-gateway-phase-v1 requires opening-fixed-services-v1");
    if (features.contains("ordered-fixed-locations-v1") &&
        (!features.contains("fixed-site-opening-v1") || !features.contains("opening-registration-v1")))
        fail(context, "ordered-fixed-locations-v1 requires fixed-site-opening-v1 and opening-registration-v1");
    if (features.contains("fixed-site-opening-v1") && !features.contains("fixed-gateway-opening-v1"))
        fail(context, "fixed-site-opening-v1 requires fixed-gateway-opening-v1");
    if (features.contains("fixed-gateway-opening-v1") &&
        (!features.contains("fixed-world-opening-v1") || !features.contains("initialized-computers-v3")))
        fail(context, "fixed-gateway-opening-v1 requires fixed-world-opening-v1 and initialized-computers-v3");
    if (features.contains("company-factory-v1") && !features.contains("company-world-v1"))
        fail(context, "company-factory-v1 requires company-world-v1");
    requireGameplay({"financial-record-v1"});
    if (features.contains("financial-record-bank-index-v1") && !features.contains("financial-record-v1"))
        fail(context, "financial-record-bank-index-v1 requires financial-record-v1");
    if (features.contains("financial-record-bank-birth-v1") && !features.contains("financial-record-bank-index-v1"))
        fail(context, "financial-record-bank-birth-v1 requires financial-record-bank-index-v1");
    if (features.contains("legacy-company-growth-flow-v1") && !features.contains("company-growth-v1"))
        fail(context, "legacy-company-growth-flow-v1 requires company-growth-v1");
    if (features.contains("company-growth-effects-v1") && !features.contains("company-growth-v1"))
        fail(context, "company-growth-effects-v1 requires company-growth-v1");
    if (features.contains("membership-fee-effects-v1") && !features.contains("membership-fee-v1"))
        fail(context, "membership-fee-effects-v1 requires membership-fee-v1");
    requireGameplay({"legacy-actor-account-flow-v1"});
    if (features.contains("membership-fee-notice-v1") && !features.contains("membership-fee-v1"))
        fail(context, "membership-fee-notice-v1 requires membership-fee-v1");
    if (features.contains("financial-record-agent-code-v1") && !features.contains("financial-record-v1"))
        fail(context, "financial-record-agent-code-v1 requires financial-record-v1");
    requireGameplay({
        "person-factory-v1",
        "company-administrators-v2",
        "company-admin-replacement-v1",
        "voice-phone-v1",
        "voice-identification-v1",
        "initialized-computers-v3",
        "security-reset-v3",
        "recent-hacks-v1",
        "computer-activity-v1",
        "computer-activity-v2",
        "computer-activity-v3",
        "computer-activity-v4",
        "computer-shutdown-order-v1",
        "computer-shutdown-order-v2",
        "computer-activity-order-v1",
        "computer-activity-log-fields-v1",
        "computer-activity-log-order-v1",
        "computer-activity-file-fields-v1",
        "membership-fee-v1",
        "company-stock-v1",
        "company-growth-v1",
        "proxy-disable-v1",
        "lan-locks-v1",
        "lan-arrival-v1",
        "lan-hop-v1",
        "lan-isolation-v1",
        "lan-radio-v1",
        "lan-pursuit-v1",
        "lan-probe-v1",
        "lan-probe-v2",
        "lan-probe-flow-v1",
        "lan-discovery-admission-v1",
        "lan-target-admission-v1",
        "lan-tool-selection-v1",
        "lan-spoof-v1",
        "lan-spoof-flow-v1",
        "lan-force-v1",
        "lan-force-flow-v1",
        "lan-scan-v1",
        "lan-scan-flow-v1",
        "firewall-disable-v1",
        "agent-rankings-v1",
        "agent-directory-projection-v1",
        "criminal-arrest-v1",
        "criminal-edit-v1",
        "decypher-v1",
        "decypher-target-systems-v1",
        "decypher-window-flow-v1",
        "decrypter-v1",
        "decrypter-flow-v1",
        "file-delete-mission-v2",
        "file-delete-mission-v3",
        "financial-mission-v2",
        "world-mail-v10",
        "world-mail-v9",
        "world-mail-v8",
        "all-file-theft-v1",
        "file-mission-v1",
        "mission-board-v6",
        "board-contribution-selection-v1",
    });
    if (features.contains("decypher-target-systems-v1") && !features.contains("decypher-v1"))
        fail(context, "decypher-target-systems-v1 requires decypher-v1");
    if (features.contains("high-security-review-systems-v1") && !features.contains("high-security-v3"))
        fail(context, "high-security-review-systems-v1 requires high-security-v3");
    if ((features.contains("hardware-market-v1") || features.contains("hardware-market-v2")) && !gameplay)
        fail(context, "hardware-market-v1/v2 require behaviors-v1");
    if (features.contains("hardware-order-effects-v1") && !features.contains("hardware-market-v1") &&
        !features.contains("hardware-market-v2"))
        fail(context, "hardware-order-effects-v1 requires a hardware market feature");
    if (features.contains("hardware-delivery-refund-v1") && !features.contains("hardware-market-v1") &&
        !features.contains("hardware-market-v2") && !features.contains("hardware-delivery-v1"))
        fail(context, "hardware-delivery-refund-v1 requires a hardware market or delivery feature");
    if (features.contains("hardware-delivery-driver-v1") && !features.contains("hardware-market-v2") &&
        !features.contains("hardware-delivery-v1"))
        fail(context, "hardware-delivery-driver-v1 requires hardware-market-v2 or hardware-delivery-v1");
    requireGameplay({"hardware-default-driver-v1", "hardware-default-notice-v1", "security-bypass-v1",
                     "gateway-devices-v1", "gateway-replacement-select-v1"});
    if (features.contains("gateway-revelation-v1") && !features.contains("gateway-devices-v1"))
        fail(context, "gateway-revelation-v1 requires gateway-devices-v1");
    if (features.contains("gateway-install-effects-v1") && !features.contains("gateway-exchange-v2") &&
        !features.contains("gateway-exchange-v1"))
        fail(context, "gateway-install-effects-v1 requires a Gateway exchange feature");
    if (features.contains("gateway-install-notice-v1") && !features.contains("gateway-install-effects-v1"))
        fail(context, "gateway-install-notice-v1 requires gateway-install-effects-v1");
    if (features.contains("gateway-order-effects-v1") && !features.contains("gateway-order-notice-v1"))
        fail(context, "gateway-order-effects-v1 requires gateway-order-notice-v1");
    if (features.contains("gateway-ready-effects-v1") && !features.contains("gateway-ready-notice-v1"))
        fail(context, "gateway-ready-effects-v1 requires gateway-ready-notice-v1");
    if (features.contains("pack-gateway-delivery-rule-v1") &&
        (!features.contains("gateway-ready-effects-v1") || !features.contains("world-event-handlers-v1")))
        fail(context, "pack-gateway-delivery-rule-v1 requires gateway-ready-effects-v1 and world-event-handlers-v1");
    requireGameplay({
        "task-startup-v1",
        "revelation-launch-v1",
        "revelation-dispatch-v1",
        "revelation-clock-v1",
        "campaign-deferred-v1",
        "campaign-task-routing-v1",
        "campaign-task-routing-v2",
        "faith-local-v1",
        "faith-target-v1",
        "gateway-exchange-v1",
        "gateway-exchange-v2",
        "gateway-install-effects-v1",
        "gateway-install-legacy-v1",
        "gateway-install-notice-v1",
        "gateway-ready-notice-v1",
        "gateway-delivery-v1",
        "gateway-order-notice-v1",
        "gateway-order-effects-v1",
        "gateway-order-legacy-v1",
        "gateway-removal-notice-v1",
        "gateway-legacy-notice-v1",
        "gateway-removal-admission-v1",
        "legacy-gateway-ready-effects-v1",
        "gateway-restore-v1",
        "gateway-catalogue-v1",
        "file-deleter-v1",
        "file-deleter-pickup-v2",
        "voice-transfer-v1",
        "voice-waveform-v1",
        "file-copier-v1",
        "file-copier-reselect-v2",
        "file-target-task-v1",
        "password-breaker-v2",
        "software-market-price-v1",
    });
    if (features.contains("software-market-quotes-v2") && !features.contains("software-market-v1")) fail(context, "software-market-quotes-v2 requires software-market-v1");
    requireGameplay({
        "software-market-v1",
        "world-link-policy-v1",
        "tutorial-progression-v6",
        "task-cpu-policy-v1",
        "task-registry-policy-v1",
        "task-registry-policy-v2",
        "session-clock-v2",
        "session-start-date-v1",
        "session-opening-mode-v1",
    });
    if (features.contains("session-world-warm-up-v1") && !features.contains("session-start-date-v1"))
        fail(context, "session-world-warm-up-v1 requires session-start-date-v1");
    requireGameplay({"starter-missions-v1", "offer-compatibility-rules-v1", "recent-hack-rule-selector-v1",
                     "security-reset-rule-selector-v1", "npc-dispatch-rule-selector-v1", "fine-expiry-rule-selector-v1",
                     "loan-interest-rule-selector-v1", "fine-followup-rule-selector-v1", "npc-attempt-rule-selector-v1",
                     "gateway-delivery-selector-v1", "plot-scene-rule-selector-v1"});
}

constexpr std::string_view scriptRuntimeContract = "org.hackerelite.lua-5.5.1.v1307";
constexpr PackLoadContract gamePackContract{
    {supportsFeature, validatePrerequisites},
    scriptRuntimeContract,
    "hacker-elite.pack-gameplay.v1",
    "hacker-elite.gameplay-selection.v1",
    PackLoadContract::Rename{legacyBasePackId, basePackId},
};

} // namespace

std::size_t plotSceneVersion(const std::set<std::string> &features) {
    for (std::size_t version = plotSceneFeatures.size(); version > 0; --version) {
        if (features.contains(std::string(plotSceneFeatures[version - 1])))
            return version;
    }
    return 0;
}

const PackLoadContract &hackerElitePackContract() {
    return gamePackContract;
}

ContentPack ContentPack::load(const std::filesystem::path &directory, const IcuData *data) {
    return load(directory, gamePackContract, data);
}

CatalogSet CatalogSet::load(const std::vector<std::filesystem::path> &directories, const IcuData *data) {
    return load(directories, gamePackContract, data);
}

} // namespace HackerElite
