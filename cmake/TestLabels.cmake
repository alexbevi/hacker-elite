# Test domains aid discovery. Extended checks contain broad matrices or journeys.
# They are selected explicitly when the changed contract needs that coverage.
function(label_test_domain domain)
    set_property(TEST ${ARGN} APPEND PROPERTY LABELS "domain:${domain}")
endfunction()

label_test_domain(debug
    debug-log-contract
    script-debug-contract
    debug-cli-contract)

set_property(TEST lua-gameplay bank-administration-contract ordinary-target-contract console-page-contract file-server-page-contract internal-services-contract test-machine-contract company-menu-contract database-menu-contract criminal-entry-contract company-contact-contract financial-customer-contract bank-account-opening-contract stock-market-browsing-contract bank-transfer-page-contract voice-phone-contract remote-password-contract stock-market-menu-contract mainframe-menu-contract lan-menu-contract lan-force-contract lan-subnet-contract campaign-startup-contract incoming-mail-contract mission-packs-journey-contract APPEND PROPERTY LABELS case-selectable)

label_test_domain(missions
    mission-packs-journey-contract
    actor-world-contract
    gateway-seizure-contract
    obituary-contract
    obituary-capture-contract
    player-financial-contract
    player-balance-change-contract
    mission-advance-balance-contract
    player-runtime-contract
    fine-generation-contract
    fine-assignment-contract
    fine-advance-balance-contract
    fine-payment-contract
    fine-due-dispatch-contract
    fine-schedule-contract
    fine-expiry-contract
    fine-failure-contract
    fine-abandonment-contract
    fine-confirmation-contract
    money-transfer-investigation-contract
    financial-mission-generation-contract
    financial-mission-contract
    account-change-generation-contract
    remove-computer-generation-contract
    remove-user-generation-contract
    frame-user-generation-contract
    account-change-mission-contract
    remove-computer-mission-contract
    remove-computer-mail-contract
    trace-user-mission-contract
    trace-user-mail-contract
    account-change-mail-contract
    academic-mission-generation-contract
    social-mission-generation-contract
    criminal-mission-generation-contract
    record-mission-contract
    record-change-mission-contract
    company-admin-replacement-contract
    company-administrators-contract
    person-factory-contract
    world-population-contract
    social-security-world-contract
    criminal-world-contract
    criminal-edit-contract
    criminal-opening-contract
    high-security-contract
    high-security-authority-contract
    company-world-contract
    monthly-company-growth-contract
    file-server-factory-contract
    central-mainframe-factory-contract
    lan-factory-contract
    mainframe-access-contract
    mainframe-menu-contract
    lan-menu-contract
    lan-main-server-contract
    lan-main-server-guard-contract
    lan-pursuit-contract
    lan-force-contract
    lan-log-server-contract
    lan-status-nodes-contract
    lan-modem-contract
    lan-terminal-contract
    lan-generated-entry-contract
    lan-locks-contract
    lan-bridge-contract
    lan-subnet-contract
    lan-radio-contract
    agent-directory-contract
    internal-services-factory-contract
    all-theft-birth-contract
    all-deletion-birth-contract
    delivery-server-contract
    initialized-computers-contract
    password-challenges-contract
    password-authority-contract
    mission-generation-contract
    npc-mission-dispatch-contract
    mission-expiry-contract
    mission-contact-facts-contract
    mission-contact-contract
    mission-journey-contract
    all-theft-journey-contract
    all-theft-protected-journey-contract
    all-theft-mainframe-journey-contract
    all-theft-lan-journey-contract
    all-deletion-journey-contract
    all-deletion-mainframe-journey-contract
    all-deletion-lan-journey-contract
    trace-user-journey-contract
    remove-user-journey-contract
    frame-hacking-journey-contract
    frame-destruction-journey-contract
    frame-financial-journey-contract
    account-change-journey-contract
    remove-computer-journey-contract
    fine-payment-journey-contract
    fine-additional-payment-journey-contract
    fine-payment-reselection-journey-contract
    fine-expiry-journey-contract
    fine-abandonment-journey-contract
    fine-additional-expiry-journey-contract
    fine-additional-abandonment-journey-contract
    fine-expiry-reselection-journey-contract
    fine-abandonment-reselection-journey-contract
    deletion-mission-journey-contract
    encrypted-mission-journey-contract
    academic-mission-journey-contract
    social-mission-journey-contract
    criminal-mission-journey-contract
    financial-mission-journey-contract
    skilled-career-journey-contract
    financial-trace-mission-journey-contract
    mission-board-contract
    all-file-theft-contract
    all-deletion-news-contract
    console-page-contract
    console-operations-contract
    offline-recovery-contract
    all-deletion-generation-contract
    all-theft-generation-contract
    all-theft-dispatch-contract
    all-deletion-dispatch-contract
    file-mission-contract
    mission-board-page-contract
    mission-contact-page-contract
    mission-pane-contract)

label_test_domain(bank
    bank-administration-contract
    company-contact-contract
    bank-transfer-page-contract
    bank-transfer-access-contract
    bank-robbery-contract
    bank-robbery-admission-contract
    bank-robbery-outcome-contract
    bank-robbery-dispatch-contract
    bank-transfer-contract
    player-bank-transfer-contract
    financial-customer-contract
    bank-account-opening-contract
    financial-access-contract
    financial-record-contract
    financial-opening-contract
    financial-world-contract
    financial-bank-contract
    bank-loan-interest-contract
    recurring-interest-contract
    membership-fee-contract
    session-interest-contract
    scheduled-interest-settlement-contract
    bank-account-contract
    bank-contract
    finance-contract)

label_test_domain(gateway
    gateway-catalogue-contract
    gateway-catalogue-page-contract
    gateway-layout-contract
    gateway-connection-contract
    gateway-boot-contract
    gateway-explanation-contract
    gateway-selection-contract
    gateway-definitions-contract
    gateway-definitions-probe)

label_test_domain(security
    decypher-task-contract
    decypher-contract
    initialized-authority-contract
    initialized-service-journey-contract
    access-code-contract
    proxy-disable-contract
    firewall-disable-contract
    security-reset-contract
    password-task-contract
    password-screen-task-contract
    trace-tracker-contract
    session-security-contract
    session-access-logs-contract
    remote-logs-contract
    log-deleter-contract
    log-undeleter-contract
    log-modifier-contract
    log-modifier-ui-contract
    ip-lookup-contract
    log-undeleter-task-contract
    log-undeleter-ui-contract
    log-trace-contract
    all-theft-consequence-contract
    trace-admission-contract
    computer-hacked-news-contract
    trace-breach-contract
    log-deleter-task-contract
    log-deleter-ui-contract
    tracing-journey-contract
    session-system-security-contract
    proxy-disable-task-contract
    firewall-disable-task-contract
    session-security-reset-contract
    security-reset-schedule-contract
    recent-hacks-schedule-contract
    security-reset-journey-contract
    world-security-contract
    password-breaker-contract
    world-authentication-contract
    voice-phone-contract
    voice-identification-contract
    internal-services-contract
    uplink-administration-contract
    company-menu-contract
    database-menu-contract
    test-machine-contract)

label_test_domain(files
    voice-analyser-contract
    voice-transfer-contract
    ordinary-target-contract
    file-server-rows-contract
    file-deleter-task-contract
    file-deleter-contract
    decrypter-contract
    decrypter-task-contract
    file-copier-contract
    file-copier-task-contract
    file-server-page-contract
    session-files-contract
    file-bank-contract
    memory-contract)

label_test_domain(mail
    mission-reward-balance-contract
    session-mail-contract
    all-deletion-completion-contract
    all-theft-completion-contract
    world-mail-contract
    mail-files-contract
    mail-address-book-contract
    mail-composer-contract
    mail-reader-contract)

label_test_domain(market
    hardware-market-page-contract
    software-market-page-contract
    software-market-contract
    software-launcher-contract)

label_test_domain(tutorial
    tutorial-hack-contract
    tutorial-replay-contract
    tutorial-progression-contract)

label_test_domain(audio
    audio-preferences-contract
    gateway-sounds-contract
    loading-sounds-contract
    click-sound-contract
    frontend-music-contract
    menu-music-contract
    audio-output-contract
    effect-voices-contract
    un05-contract
    notification-sounds-contract)

label_test_domain(startup
    obituary-screen-contract
    seizure-ending-contract
    startup-routing-contract
    event-pump-contract
    login-restore-contract
    quicksave-contract
    session-startup-contract
    campaign-startup-contract
    registration-contract
    public-server-membership-contract
    public-server-membership-window
    public-server-menu-contract
    public-server-menu-window
    public-server-about-contract
    public-server-about-window
    initial-loading-contract
    initial-loading-window
    login-screen-contract
    login-loading-contract
    login-loading-window
    login-help-contract
    login-help-window
    login-roster-contract
    login-roster-window
    login-actions-contract
    login-exit-window
    window-lifecycle
    default-launch-contract)

label_test_domain(profiles
    onboarding-profile-contract
    onboarding-profile-probe
    login-retirement-contract
    login-retirement-window
    profile-retirement-contract
    profile-directory-contract
    profile-directory-probe)

label_test_domain(session
    session-exit-contract
    session-autosave-contract
    session-opening-contract
    session-opening-probe
    session-storage-contract
    legacy-pack-contract
    session-storage-probe
    pack-simulation-contract
    session-record-contract
    all-file-theft-record-contract
    file-server-layout-record-contract
    file-server-layout-storage-contract
    world-capacity-record-contract
    world-capacity-storage-contract
    bank-robbery-record-contract
    record-bank-contract
    academic-edit-contract
    social-security-edit-contract
    academic-record-contract
    social-security-record-contract
    criminal-record-contract
    session-record-probe
    session-creation-contract
    session-creation-probe
    computer-name-contract
    session-clock-contract
    session-start-date-contract
    session-start-date-probe
    game-date-contract
    game-date-probe)

label_test_domain(scripts
    pack-engine-contract
    lua-gameplay
    editable-pack-contract
    editable-desktop-pack-contract
    behavior-selection
    behavior-lifecycle
    gameplay-pack-probe
    gameplay-pack-contract
    script-probe
    script-program-contract
    extended-float-contract
    task-cpu-policy-contract
    task-registry-contract)

label_test_domain(resources
    archive-probe
    resources-probe
    tiff-probe
    resources-lifecycle
    image-rendering
    image-transforms)

label_test_domain(ui
    criminal-entry-contract
    criminal-record-page-contract
    cypher-grid-contract
    public-service-entry-contract
    stock-market-browsing-contract
    remote-password-contract
    stock-market-menu-contract
    lan-router-entry-contract
    lan-scan-task-contract
    lan-probe-task-contract
    academic-page-contract
    social-security-page-contract
    help-page-contract
    news-reader-contract
    desktop-world-contract
    desktop-npc-trace-contract
    desktop-contract
    desktop-recovery-contract
    desktop-gateway-contract
    desktop-clock-contract
    links-contract
    links-filter-contract
    compact-map-contract
    map-handoff-contract
    scroll-bar-contract
    preferences-contract
    hardware-contract
    status-contract
    desktop-quick-link-contract
    desktop-connection-contract
    desktop-dialler-contract
    desktop-disconnect-contract
    expanded-map-contract
    route-edit-contract
    hud-cpu-contract
    hud-notifications-contract
    hud-toolbar-contract
    hud-header-contract
    world-map-viewport-contract
    world-map-layout-contract
    theme-contract
    login-rendering
    field-captions-contract
    tooltip-contract
    configured-input-contract
    login-input-contract
    login-pointer-contract
    message-box-contract)

label_test_domain(catalog
    catalog-probe
    catalog-selection
    catalog-format
    catalog-login-rendering
    catalog-login-window
    base-catalog-contract
    base-catalog-probe)

label_test_domain(text
    font-contract
    text-rendering
    remote-text-rendering
    message-contract
    message-probe
    text-buffer-contract
    caption-reveal-contract
    text-probe
    shaping-contract
    shape-probe
    paragraph-contract
    paragraph-probe
    wrapping-contract
    wrap-probe
    font-fallback-contract
    fallback-probe
    utf8-validation-contract
    unicode-rendering)

set_property(TEST
    session-record-probe
    session-creation-probe
    session-opening-probe
    session-storage-probe
    recurring-interest-contract
    tutorial-hack-contract
    mission-journey-contract
    all-theft-journey-contract
    all-theft-protected-journey-contract
    all-theft-mainframe-journey-contract
    all-theft-lan-journey-contract
    all-deletion-journey-contract
    all-deletion-mainframe-journey-contract
    all-deletion-lan-journey-contract
    trace-user-journey-contract
    remove-user-journey-contract
    frame-hacking-journey-contract
    frame-destruction-journey-contract
    frame-financial-journey-contract
    account-change-journey-contract
    remove-computer-journey-contract
    fine-payment-journey-contract
    fine-additional-payment-journey-contract
    fine-payment-reselection-journey-contract
    fine-expiry-journey-contract
    fine-abandonment-journey-contract
    fine-additional-expiry-journey-contract
    fine-additional-abandonment-journey-contract
    fine-expiry-reselection-journey-contract
    fine-abandonment-reselection-journey-contract
    deletion-mission-journey-contract
    encrypted-mission-journey-contract
    tutorial-replay-contract
    academic-mission-journey-contract
    social-mission-journey-contract
    criminal-mission-journey-contract
    financial-mission-journey-contract
    skilled-career-journey-contract
    financial-trace-mission-journey-contract
    security-reset-journey-contract
    initialized-service-journey-contract
    test-machine-contract
    help-page-contract
    desktop-world-contract
    catalog-format
    paragraph-contract
    APPEND PROPERTY LABELS extended)

# New tests need an owning domain before they enter the default registry.
set_property(TEST compiler-cache-tooling APPEND PROPERTY LABELS domain:tooling)
set_property(TEST audit-coverage audit-coverage-tooling APPEND PROPERTY LABELS domain:tooling)
set_property(TEST developer-check-tooling APPEND PROPERTY LABELS domain:tooling)
set_property(TEST opening-trace-tooling APPEND PROPERTY LABELS domain:tooling)
if(TEST replay-job-tooling)
    set_property(TEST replay-job-tooling APPEND PROPERTY LABELS domain:tooling)
endif()
set_property(TEST comment-ratchet comment-ratchet-tooling APPEND PROPERTY LABELS domain:tooling)

set_property(TEST npc-mission-uptake-contract active-caught-contract npc-mission-attempt-contract caught-immediate-contract caught-response-contract caught-connection-contract APPEND PROPERTY LABELS domain:security)
set_property(TEST npc-transfer-attempt-contract APPEND PROPERTY LABELS domain:security extended)
set_property(TEST npc-shutdown-attempt-contract APPEND PROPERTY LABELS domain:security extended)
set_property(TEST tracing-journey-contract APPEND PROPERTY LABELS extended)
set_property(TEST npc-file-attempt-contract APPEND PROPERTY LABELS domain:security)
set_property(TEST npc-mission-uptake-contract npc-file-attempt-contract APPEND PROPERTY LABELS extended)
set_property(TEST incoming-mail-contract APPEND PROPERTY LABELS domain:mail)
set_property(TEST actor-connections-contract APPEND PROPERTY LABELS domain:missions)
set_property(TEST actor-ratings-contract actor-history-contract APPEND PROPERTY LABELS domain:missions)

set_property(TEST person-legal-contract scheduled-legal-contract caught-legal-contract APPEND PROPERTY LABELS domain:missions)

get_property(registered_tests DIRECTORY PROPERTY TESTS)
foreach(check IN LISTS registered_tests)
    get_property(labels TEST "${check}" PROPERTY LABELS)
    if(NOT "${labels}" MATCHES "(^|;)domain:")
        message(FATAL_ERROR "Test ${check} needs a domain in cmake/TestLabels.cmake")
    endif()
endforeach()
