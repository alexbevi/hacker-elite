-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("navigation", "hacker-elite:help", "")
    host.test("actions", "hacker-elite:help", "")
    host.test("replacement", "hacker-elite:help", "guide")
    return nil
end

local function navigation()
    local root = host.open()
    assert(root == "20")
    local categories = {
        {40, 41, 42, 43, 44, 45, 46, 47},
        {21, 22, 23, 24, 25, 26, 48, 27},
        {28, 29, 30, 31, 32},
        {35, 36, 37, 38, 49, 50, 51},
    }
    local function checkMenu(menu)
        assert(host.handle(menu, "return", true) == "")
        assert(host.handle(menu, "escape", true) == "")
    end

    checkMenu(root)
    for choice, pages in ipairs(categories) do
        local menu = host.handle(root, tostring(choice), true)
        assert(menu == tostring(pages[1]))
        checkMenu(menu)
        for index = 2, #pages do
            local page = host.handle(menu, tostring(index - 1), true)
            assert(page == tostring(pages[index]))
            assert(host.handle(page, "escape", true) == "")
            assert(host.handle(page, "return", false) == page)
            assert(host.handle(page, "return", true) == menu)
            assert(host.handle(page, "back", false) == menu)
        end
        assert(host.handle(menu, tostring(#pages), true) == root)
    end
    return nil
end

local function actions()
    assert(host.handle("42", "mail", true) == "42")
    assert(host.command() == "document.mail" and host.argument() == "getting-started.tools")
    assert(host.handle("42", "return", true) == "40")
    assert(host.command() == "")
    assert(host.handle("20", "5", true) == "20")
    assert(host.command() == "close" and host.argument() == "")
    return nil
end

local function replacement()
    assert(host.open() == "guide")
    assert(host.handle("guide", "read", true) == "read")
    assert(host.handle("read", "escape", true) == "read")
    assert(host.command() == "close")
    return nil
end

return { cases = cases, navigation = navigation, actions = actions, replacement = replacement }
