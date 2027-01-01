-- SPDX-License-Identifier: GPL-3.0-or-later
local filter, first, next_page = "stock_market_filter", "stock_market_row 0", "stock_market_next"
local buy, sell, position = "stock_market_buy", "stock_market_sell", "stock_market_position"
local company = "Market Fixture 101"
local prices = {91, 120, 110, 109, 108, 107, 106, 105, 104, 103, 102, 101}
local months = {"January", "December", "November", "October", "September", "August",
                "July", "June", "May", "April", "March", "February"}

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function key(name)
    host.key(name, false)
end

local function wait(frames)
    for i = 1, frames or 12 do
        host.tick(110)
        local error = host.diagnostic()
        assert(error == "", error)
    end
end

local function reload(manifest)
    host.select_manifest("ticker", manifest)
    key("F5")
end

local function visible(id)
    return host.bounds(id, "w") > 0
end

local function starts_with(id, prefix)
    return string.sub(host.caption(id), 1, #prefix) == prefix
end

local function login(password)
    click("useridscreen_code")
    key("Escape")
    host.text_input(password)
    click("useridscreen_proceed")
    wait()
end

local function apply_filter(text)
    click(filter)
    host.text_input(text)
    key("Return")
    wait(1)
end

local function check_chart()
    local ink = host.color("TitleText")
    host.read_frame()
    for i, quote in ipairs(prices) do
        local x = 445 - (i - 1) * 27
        local y = 149 + 66 * (150 - quote) // 150
        assert(host.rgba(x, y) == (ink << 8 | 255), "Wrong chart point for " .. months[i])
    end
    assert(host.rgba(445, 170) >> 8 ~= ink, "Market chart filled the area outside the line")
end

local function check_history(year)
    for i, month in ipairs(months) do
        local row = "stock_market_month " .. i
        local expected = month .. " " .. (i == 1 and year or year - 1) .. "    " .. prices[i] .. "c"
        assert(visible(row) and host.caption(row) == expected, expected)
    end
    check_chart()
end

local function preview_filter(text)
    local draft = text .. " draft"
    click(filter)
    host.text_input(" draft")
    local editor, before = host.control(filter), host.record()
    reload("invalid")
    assert(host.diagnostic() ~= "" and host.modal() and not host.exists("partial"))
    assert(host.control(filter) == editor and host.caption(filter) == draft)
    click("msgbox_close")
    click(filter)
    reload("replacement")
    assert(host.caption("query") == draft and host.highlighted("query"))
    reload("routing")
    assert(host.caption("query") == draft and host.highlighted("query"))
    key("Return")
    assert(host.diagnostic() == "" and host.caption("query") == draft)
    reload("original")
    assert(host.caption(filter) == draft and host.highlighted(filter))
    assert(starts_with(first, "Market Fixture 115") and host.record() == before)
end

local function preview_selection()
    local before = host.record()
    reload("selection")
    assert(host.diagnostic() == "")
    assert(starts_with(first, "Market Fixture 115") and not visible("stock_market_row 1"))
    assert(not visible(next_page))

    local first_row = host.control(first)
    reload("bad-selection")
    assert(host.diagnostic() ~= "" and host.modal())
    assert(host.control(first) == first_row and starts_with(first, "Market Fixture 115"))
    click("msgbox_close")
    reload("original")
    assert(host.diagnostic() == "" and starts_with(first, "Fixture Company"))
    assert(host.record() == before)
end

local function preview_navigation(query)
    reload("navigation")
    local world = host.record()
    assert(starts_with("nav_quote", "Market Fixture 115"))
    click("nav_query")
    key("Escape")
    host.text_input(company)
    local control = host.control("nav_quote")
    click("nav_reject")
    assert(host.contains(host.diagnostic(), "Quote page offset is outside the filtered list") and host.modal())
    assert(host.control("nav_quote") == control and host.caption("nav_query") == company)
    assert(host.record() == world)
    click("msgbox_close")

    click("nav_query")
    key("Escape")
    host.text_input(query)
    click("nav_apply")
    wait(1)
    assert(starts_with("nav_quote", "Market Fixture 115") and host.control("nav_quote") ~= control)
    click("nav_quote")
    wait(1)
    assert(host.exists("nav_list"))
    click("nav_list")
    wait(1)
    assert(starts_with("nav_quote", "Market Fixture 101") and host.caption("nav_query") == query)
    reload("original")
    assert(starts_with(first, "Market Fixture 101"))
    click(next_page)
    wait(1)
    assert(starts_with(first, "Market Fixture 115"))
    click("stock_market_apply_filter")
    wait(1)
    assert(starts_with(first, "Market Fixture 101"))
end

local function browse(market)
    assert(host.difficulty() == 120)
    click("useridscreen_name")
    host.text_input("guest")
    login("incorrect")
    assert(host.principal() == 0)
    login("guest")
    local quotes = "menuscreentext 0 7 " .. market
    click(quotes)
    host.snapshot()
    assert(starts_with(first, "Fixture Company"))
    preview_selection()
    local query = "mArKeT fIXtUrE"
    apply_filter(query)
    assert(host.caption(first) == "Market Fixture 101    91c    -24%")
    assert(starts_with("stock_market_row 13", "Market Fixture 114"))
    click(next_page)
    wait(1)
    assert(starts_with(first, "Market Fixture 115"))
    assert(not visible("stock_market_row 1") and not visible(next_page))
    preview_filter(query)

    local year = host.year()
    click(first)
    wait(1)
    assert(not visible(first) and not host.can_trade())
    assert(not visible(buy) and not visible(sell) and not visible(position))
    check_history(year)
    reload("replacement")
    assert(host.exists("ticker") and not host.exists("order"))
    reload("original")
    check_history(year)
    click("stock_market_back")
    wait(1)
    assert(starts_with(first, "Market Fixture 115") and host.caption(filter) == query .. " draft")
    preview_navigation(query)
    click("stock_market_back")
    wait()
    click(quotes)
    host.home()
    assert(host.principal() == 0 and not host.exists(first))
    assert(host.same_companies() and host.same_finances(), "Browsing changed the world or RNG")
    return nil
end

local function check_position(shares, paid, cash, value)
    assert(host.shares(company) == shares and host.paid(company) == paid)
    assert(host.cash() == cash and host.other_balance() == 2000)
    local caption = shares .. " shares    Paid " .. paid .. "c    Value " .. value .. "c    Profit " .. (value - paid) .. "c"
    assert(host.caption(position) == caption, caption)
end

local function order(button)
    click(button)
    wait(1)
    assert(not host.modal())
end

local function reject_order()
    local bought, logs = host.record(), host.logs()
    reload("routing")
    local control = host.control("order")
    click("order")
    host.key("F9", true)
    assert(not host.modal() and host.control("order") == control and host.record() == bought)
    key("F9")
    assert(host.contains(host.diagnostic(), "Rejected proposed holding") and host.modal())
    assert(host.control("order") == control and host.record() == bought)
    click("msgbox_close")
    reload("original")
    assert(host.record() == bought and host.logs() == logs)
    check_chart()
end

local function trade_default()
    local fines, logs = host.missions(), host.logs()
    assert(host.prepare_buy(company))
    order(buy)
    assert(not host.commit() and host.logs() == logs + 1, "Stale order published a second purchase")
    check_position(10, 910, 90, 910)
    reject_order()
    check_position(10, 910, 90, 910)
    order(buy)
    order(buy)
    check_position(30, 2730, -1730, 2730)
    assert(host.missions() == fines + 2)
    local after = host.logs()
    order(buy)
    assert(host.logs() == after, "Insufficient funds wrote a receipt")
    check_position(30, 2730, -1730, 2730)
    order(sell)
    -- The binary80 fraction falls below 1820 before truncation.
    check_position(20, 1819, -820, 1820)
    assert(host.logs() == after + 1)
end

local function refresh()
    assert(host.prepare_buy(company))
    host.grow()
    wait(1)
    local updated = host.record()
    assert(not host.commit() and host.record() == updated, "Order survived a change in price")
    check_position(4, 200, 800, 4)
    local old = host.control(position)
    reload("original")
    assert(host.control(position) ~= old)
    check_position(4, 200, 800, 4)
    check_chart()
end

local function trade(market, custom, restore)
    host.connect()
    click("messagescreen_click 1 " .. market)
    wait()
    click("menuscreentext 0 4 " .. market)
    click("useridscreen_name")
    host.text_input("operator")
    login("fixture-market-code")
    assert(host.can_trade())
    click("menuscreentext 0 7 " .. market)
    apply_filter(company)
    if restore then
        local suffix = (custom and "4" or "20") .. " held"
        assert(string.sub(host.caption(first), -#suffix) == suffix)
    end
    host.snapshot()
    click(first)
    wait(1)
    assert(visible(buy) and visible(sell))
    check_chart()
    assert(host.same_finances(), "Opening the chart changed positions, accounts or RNG")

    local logs = host.logs()
    if restore then
        if custom then
            check_position(4, 200, 800, 364)
            refresh()
            assert(host.logs() == logs)
        else
            check_position(20, 1819, -820, 1820)
            order(sell)
            check_position(10, 909, 90, 910)
            order(sell)
            check_position(0, 0, 1000, 0)
            assert(host.logs() == logs + 2)
        end
    else
        order(sell)
        assert(host.cash() == 1000 and host.positions() == 0 and host.logs() == logs)
        if custom then
            order(buy)
            check_position(4, 200, 800, 364)
            assert(host.logs() == logs + 1)
        else
            trade_default()
        end
    end
    host.home()
    if not restore then host.save() end
    return nil
end

return { browse = browse, trade = trade }
