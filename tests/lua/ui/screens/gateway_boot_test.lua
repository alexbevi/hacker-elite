-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("packages", "hacker-elite:gateway-boot", "")
    host.test("checks", "hacker-elite:gateway-boot", "")
    return nil
end

local function advance(phase)
    return host.step("handle", phase, 0, false)
end

local function packages()
    local bands = {
        "core", "kernel", "loader", "gateway", "memory", "status", "finance",
        "mail", "mission", "clock", "multitasking", "map", "communications",
        "communications", "communications", "security", "utilities", "tutorial",
        "renderer", "connect",
    }
    for i, name in ipairs(bands) do
        for _, width in ipairs({10 * i - 10, 10 * i - 1}) do
            host.expect_width("downloadingUOS", width)
            host.expect_format("format_label", "downloadingUOS_prog", "hacker-elite:boot.percent",
                               "percent", width // 2, false)
            host.expect_strings("set_label", "downloadingUOS_current", "hacker-elite:boot.package." .. name)
            host.expect_integer("wait", 100)
            assert(advance("sample") == "sample")
        end
    end
    return nil
end

local function checks()
    host.expect_width("downloadingUOS", 200)
    host.expect_format("format_label", "downloadingUOS_prog", "hacker-elite:boot.percent", "percent", 100, false)
    host.expect_integer("wait", 500)
    local phase = advance("sample")
    host.expect_call("clear_panel")
    local rows = {
        "cpu", "modem", "memory", "integrity", "security", "files", "tsr",
        "run-kernel", "kernel-init", "network", "copier", "deleter", "tasks", "gui",
    }
    for index, name in ipairs(rows) do
        if index > 1 then
            host.expect_label("label", "syscheckUOS_OK_" .. (index - 2), "hacker-elite:boot.ok",
                              450, 90 + index * 20, 30, 15)
        end
        host.expect_label("label", "syscheckUOS_" .. (index - 1), "hacker-elite:boot.check." .. name,
                          20, 110 + index * 20, 400, 15)
        host.expect_string_integer("play", "done.wav", 25)
        host.expect_integer("wait", 250)
        phase = advance(phase)
    end
    host.expect_integer("wait", 250)
    phase = advance(phase)
    host.expect_call("finish")
    assert(advance(phase) == "")
    return nil
end

return {cases = cases, packages = packages, checks = checks}
