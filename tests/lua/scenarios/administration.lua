-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "128.185.0.8"
local entry = "menuscreentext 7 13 " .. address
local files = "menuscreentext 0 14 " .. address
local security = "menuscreentext 1 9 " .. address
local logs = "menuscreentext 2 10 " .. address
local exit = "menuscreentext 3 1 " .. address
local proceed = "cypherscreen_proceed"
local secret = "native-admin"

local function cases(synthetic)
    local function add(name, pack, preview)
        host.scenario(name, "en", pack or "", "", synthetic and preview or "", 12345, false)
    end
    add("administration")
    add("administration-denied")
    add("administration-stale")
    add("administration-menu-stale")
    add("administration-security", "", "switches")
    add("administration-security-wide")
    add("administration-security-empty")
    if synthetic then
        add("administration-reload", "", "shortcuts")
        add("administration-security-routing", "", "switches")
    end
    add("administration-return-main", "administration-return-main")
    add("administration-return-rejected", "administration-return-rejected")
    add("administration-return-eligibility-main", "administration-return-eligibility-main")
    add("administration-return-eligibility-rejected", "administration-return-eligibility-rejected")
    add("administration-return-source-main", "administration-return-source-main")
    add("administration-return-source-invalid", "administration-return-source-invalid")
    for _, suffix in ipairs({"custom", "cypher-failure", "menu-failure", "files-failure", "logs-failure"}) do
        local name = "administration-" .. suffix
        add(name, name)
    end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function key(name)
    host.key(name, false)
end

local function reload(manifest)
    host.manifest(manifest)
    key("F5")
end

local function reject(reason, id, control)
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, reason), diagnostic)
    assert(host.modal() and host.control(id) == control and not host.exists("partial"))
    host.dismiss()
end

local function connect(name)
    host.set("speed", 1)
    host.internal_service(address, "admin", secret)
    if name == "administration-security" or name == "administration-security-routing" then
        for _, kind in ipairs({1, 2, 4}) do host.add_system(kind, 5) end
    elseif name == "administration-security-wide" then
        for _ = 1, 64 do host.add_system(2, 5) end
    end
    host.install("Decypher", 4)
    host.save()
    host.reopen()
    local disk = host.disk()
    click("okbutton 0 0 127.0.0.1")
    host.tick(1000)
    click("linksscreen_link " .. host.link(address))
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        host.tick(110)
    end
    assert(host.destination() == address and host.principal() == "")
    local member = name == "administration-denied"
    click("useridscreen_name")
    host.text_input(member and "Agent" or "admin")
    key("Tab")
    host.text_input(member and "scenario-private-key" or secret)
    click("useridscreen_proceed")
    host.tick(2200)
    assert(host.principal() == (member and "Agent" or "admin") and host.exists(entry))
    return disk
end

local function launch(category, title)
    click("hud_software")
    host.tick(1000)
    click("hud_swmenu " .. category)
    host.tick(1000)
    local launcher = host.find_control("hud_software ", title)
    assert(launcher ~= "", title)
    click(launcher)
    local instance = host.instance(title)
    assert(instance > 0, title)
    return instance
end

local function challenge(name)
    local world, epoch, row = host.record(), host.fact("access"), host.control(entry)
    click(entry)
    if name == "administration-denied" or name == "administration-cypher-failure" then
        assert(host.control(entry) == row and host.unlocked() == -1 and host.record() == world)
        assert(host.modal() == (name == "administration-cypher-failure") and host.fact("access") == epoch)
        return false
    end
    assert(host.unlocked() == 420 and not host.exists(entry))
    assert(host.caption("cypherscreen_maintitle") == "Uplink")
    assert(host.caption("cypherscreen_subtitle") == "Enter Elliptic-Curve encryption cypher")
    if name == "administration" then host.capture("uplink-cypher") end
    local control = host.control(proceed)
    click(proceed)
    assert(host.control(proceed) == control and host.principal() == "admin" and host.fact("access") == epoch)
    if name == "administration-stale" then
        host.lock_cells(420)
        assert(host.authenticate("admin", secret))
        host.activate(proceed)
        host.tick(1)
        assert(host.principal() == "admin" and not host.exists(logs))
        return false
    end
    if name == "administration" then
        local task = launch(4, "Decypher")
        click("decypher_border " .. task)
        click("cypherscreen_cypher")
        assert(host.working("Decypher"))
        for _ = 1, 3000 do
            if host.unlocked() == 0 then break end
            host.tick(1000)
        end
        assert(host.unlocked() == 0)
    else
        host.lock_cells(name == "administration-custom" and 403 or 420)
    end
    local before = host.record()
    click(proceed)
    assert(host.record() == before, "Proceed changed the persistent record")
    if name == "administration-menu-failure" then
        assert(host.control(proceed) == control and host.modal() and host.principal() == "admin")
        assert(host.fact("access") == epoch and not host.exists(logs))
        return false
    end
    host.tick(1200)
    assert(host.unlocked() == -1 and host.principal() == (name == "administration-custom" and "Lua Admin" or "Admin"))
    assert(host.fact("access") == epoch + 1 and host.fact("security") == 1)
    assert(host.caption(files) == "Access fileserver" and host.caption(security) == "Access security")
    assert(host.caption(logs) == "Access logs" and host.caption(exit) == "Main Menu")
    if name == "administration" then host.capture("uplink-administration") end
    return true
end

local function copy_directory()
    local copy = launch(1, "File_Copier")
    click("filecopier_progress " .. copy)
    local count, source, data = host.log_count(), host.server_bank(), host.server_file(0)
    click("fileserverscreen_file 0")
    assert(host.log_count() == count + 1 and host.contains(host.last_log(), "Uplink_Agent_List"))
    for _ = 1, 200 do
        if host.choosing_destination("File_Copier") then break end
        host.tick(110)
    end
    assert(host.choosing_destination("File_Copier"))
    click("hud_memory")
    local slot = host.placement(0)
    assert(slot >= 0)
    click("memory_block " .. slot)
    assert(host.gateway_file(slot) == data and host.server_bank() == source)
    click("filecopier_close " .. copy)
    local directory = launch(10, "Uplink_Agent_List")
    assert(host.exists("agent_directory_title " .. directory))
    click("agent_directory_close " .. directory)
end

local function visit_files(name, epoch)
    local close = "fileserverscreen_click 2 " .. address
    local row, world, count = host.control(files), host.record(), host.log_count()
    assert(host.server_size() == 100 and host.server_title(0) == "Uplink_Agent_List")
    click(files)
    if name == "administration-files-failure" then
        assert(host.control(files) == row and not host.exists(close) and host.modal() and host.record() == world)
        return
    end
    assert(host.exists(close) and not host.exists(files))
    assert(host.find_control("fileserverscreen_file 0", "Uplink_Agent_List") == "fileserverscreen_file 0")
    assert(host.log_count() == count + 1 and host.last_log() == "Accessed fileserver")
    key("Escape")
    assert(host.exists(files) and not host.exists(close) and host.fact("access") == epoch)
    host.tick(1200)
    click(files)
    copy_directory()
    click(close)
    assert(host.exists(files) and not host.exists(close) and host.fact("access") == epoch)
    host.tick(1200)
end

local function replace_files_return(name, epoch)
    local close = "fileserverscreen_click 2 " .. address
    click(files)
    local control, world = host.control(close), host.record()
    assert(host.exists(close) and not host.exists(files))
    click(close)
    if name:sub(-#"-main") == "-main" then
        assert(host.exists(entry) and not host.exists(close) and not host.modal())
    else
        local diagnostics = {
            ["administration-return-eligibility-rejected"] = "Unavailable remote return destination in eligibility policy",
            ["administration-return-source-invalid"] = "Invalid remote return source classification",
        }
        reject(diagnostics[name] or "Unsupported remote return destination", close, control)
        assert(not host.exists(files) and not host.exists(entry))
    end
    assert(host.record() == world and host.fact("access") == epoch)
end

local function visit_logs(name, epoch)
    local row = host.control(logs)
    click(logs)
    if name == "administration-logs-failure" then
        assert(host.control(logs) == row and not host.exists("logscreen_close") and host.modal())
        return
    end
    assert(host.exists("logscreen_close") and not host.exists(logs) and host.computer_logs())
    if name == "administration" then host.capture("uplink-logs") end
    key("Escape")
    assert(host.exists(logs) and not host.exists("logscreen_close") and host.fact("access") == epoch)
    host.tick(1200)
    click(logs)
    click("logscreen_close")
    assert(host.exists(logs) and host.fact("access") == epoch)
    host.tick(1200)
    click(exit)
    host.tick(2200)
    assert(host.fact("access") == epoch and host.exists(entry))
    click(entry)
    assert(host.unlocked() == 420)
    click("worldmap_connect")
    assert(host.unlocked() == -1 and host.principal() == "" and host.fact("connected") == 0)
    assert(host.diagnostic() == "")
end

local function replace_security(world)
    reload("replacement")
    local control = host.control("switch")
    assert(not host.exists("securityscreen_close"))
    click("switch")
    assert(host.modal() and host.record() == world, "Replacement ignored the Proxy")
    host.dismiss()
    reload("invalid")
    reject("Rejected layout", "switch", control)
    key("Escape")
    assert(host.control("switch") == control)
    key("Return")
end

local function rejected_actions(epoch)
    local control, world = host.control("switch"), host.record()
    local function attempt(id, reason)
        click(id)
        reject(reason, "switch", control)
        assert(host.caption("switch") == "Enabled" and host.enabled(1))
        assert(host.record() == world and host.fact("access") == epoch)
    end
    attempt("files", "Invalid remote view action")
    attempt("missing", "Invalid security device index")
    attempt("switch", "Rejected status update")
    reload("original")
end

local function wide_security()
    local last = "securityscreen_systemstatus 63"
    assert(host.bounds(last, "x") == 641 and host.bounds(last, "y") == 599)
    assert(host.bounds("securityscreen_close", "y") == 686)
    click(last)
    assert(host.caption(last) == "Disabled" and not host.enabled(63) and host.enabled(0))
    assert(host.authenticate("admin", secret))
    host.activate(last)
    host.activate("securityscreen_close")
    host.tick(1)
    assert(not host.exists(security) and not host.exists(entry))
    assert(host.caption(last) == "Disabled" and not host.enabled(63) and not host.modal())
end

local function route_security(epoch, world)
    reload("routing")
    local control = host.control("switch")
    assert(not host.exists("securityscreen_close"))
    reload("missing")
    reject("Expected a parent menu", "switch", control)
    key("Return")
    assert(host.control("switch") == control, "Default key handling replaced the accepted route")
    key("Space")
    assert(host.exists(entry) and not host.exists(security) and not host.exists("switch"))
    assert(host.fact("access") == epoch and host.record() == world and host.diagnostic() == "")
end

local function visit_security(name, epoch)
    local world = host.record()
    local close, status = "securityscreen_close", "securityscreen_systemstatus "
    click(security)
    assert(host.exists(close) and not host.exists(security) and host.record() == world)
    if name == "administration-security-routing" then return route_security(epoch, world) end
    host.capture("uplink-" .. name)
    if name == "administration-security-empty" then
        assert(host.exists("securityscreen_none") and not host.exists(status .. 0))
        key("Escape")
        assert(host.exists(security) and host.fact("access") == epoch and host.principal() == "Admin")
        return
    end
    if name == "administration-security-wide" then return wide_security() end
    for index, device in ipairs({"Proxy", "Firewall", "Monitor"}) do
        local slot = index - 1
        assert(host.caption("securityscreen_systemtitle " .. slot) == device)
        assert(host.caption("securityscreen_systemlevel " .. slot) == "level 5")
        assert(host.caption(status .. slot) == "Enabled")
    end
    click(status .. 1)
    assert(host.modal() and host.record() == world and host.caption(status .. 1) == "Enabled")
    host.dismiss()
    if host.development() then replace_security(world) else key("Escape") end
    assert(host.exists(security) and not host.exists(close) and host.fact("access") == epoch)
    host.disable_system(0)
    host.tick(1200)
    click(security)
    if host.development() then rejected_actions(epoch) end
    assert(host.caption(status .. 0) == "Disabled")
    local expected = host.record_without_system(1)
    click(status .. 1)
    assert(not host.modal() and host.record() == expected)
    assert(host.caption(status .. 1) == "Disabled" and host.caption(status .. 2) == "Enabled")
    host.capture("uplink-security-changed")
    click(close)
    assert(host.exists(security) and not host.exists(close) and host.fact("access") == epoch)
end

local function replace_menu(epoch)
    local world = host.record()
    reload("replacement")
    local control = host.control("audit")
    assert(not host.exists(logs))
    click("forbidden")
    reject("Unavailable menu operation", "audit", control)
    reload("invalid")
    reject("Rejected layout", "audit", control)
    reload("routing")
    key("Space")
    assert(host.exists("logscreen_close") and not host.exists("audit"))
    click("logscreen_close")
    assert(host.exists("audit") and not host.exists(logs))
    assert(host.record() == world and host.fact("access") == epoch)
    key("Escape")
    host.tick(2200)
    assert(host.exists(entry) and not host.exists("audit") and host.fact("access") == epoch)
    click(entry)
    host.lock_cells(420)
    click(proceed)
    assert(host.exists("audit"), "A new challenge discarded the selected submenu")
    reload("original")
    host.tick(1200)
    assert(host.exists(logs) and not host.exists("audit"))
end

local function journey(name, epoch)
    if name == "administration-menu-stale" then
        assert(host.authenticate("admin", secret) and host.fact("access") ~= epoch)
        host.activate(logs)
        host.activate(exit)
        host.tick(1)
        assert(not host.exists("logscreen_close") and not host.exists(entry))
        return
    end
    if host.contains(name, "administration-security") then return visit_security(name, epoch) end
    if name == "administration-reload" then return replace_menu(epoch) end
    if host.contains(name, "administration-return-") then return replace_files_return(name, epoch) end
    if name == "administration" or name == "administration-files-failure" then
        visit_files(name, epoch)
        if name == "administration-files-failure" then return end
    end
    visit_logs(name, epoch)
end

local function run(name)
    local disk = connect(name)
    if challenge(name) then journey(name, host.fact("access")) end
    assert(host.disk() == disk)
    return nil
end

return {cases = cases, run = run}
