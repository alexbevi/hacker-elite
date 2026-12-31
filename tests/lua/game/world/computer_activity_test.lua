-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.computer-activity"
local seed = 5914482
local function plain_file(title, size, slot)
    return string.format('["%s",1,%d,%d,0,0,1.0,0]', title, size, slot)
end

local fixture_file = plain_file("fixture-data", 1, 0)
local paired_log = '[100,"15.0.0.2"," ",1,0,"Accessed File",true]'

local function cases()
    host.test("shutdown_routes", target, "")
    host.test("shutdown_sequence", target, "org.example.activity-shutdown-order")
    host.test("default_draw_order", target, "")
    host.test("log_source_address_preorder", target, "")
    host.test("maximum_world_preorder", target, "")
    host.test("log_source_storage_order", target, "org.example.activity-log-order")
    host.test("invalid_log_source_rolls_back", target, "org.example.activity-log-order")
    host.test("legacy_provider", target, "org.example.activity-custom")
    host.test("reverse_storage_order", target, "org.example.computer-order")
    host.test("invalid_visits_roll_back", target, "org.example.computer-order-rejected")
    host.test("custom_log_fields", target, "org.example.activity-log-fields")
    host.test("missing_log_bank", target, "org.example.activity-log-fields")
    host.test("invalid_log_rolls_back_prior_append", target, "org.example.activity-log-fields")
    host.test("custom_file_fields", target, "org.example.activity-file-fields")
    host.test("custom_file_no_fit", target, "org.example.activity-file-fields")
    host.test("invalid_file_rolls_back_prior_insert", target, "org.example.activity-file-fields")
    return nil
end

local function sweep(rows, date)
    return host.computer_sweep(string.format('{"date":%d,"seed":%d,"hosts":[%s]}',
        date or 100, seed, table.concat(rows, ",")))
end

local function row(address, running, capacity, next_id, files, logs)
    return string.format('["%s",%s,%d,%d,[%s],[%s]]', address, tostring(running), capacity, next_id,
        table.concat(files, ","), table.concat(logs, ","))
end

local function expect(accepted, unchanged, cursor, rows, actual, dialed)
    local saved_endpoint = dialed and string.format(',"%s"', dialed) or ""
    local expected = string.format("[%s,%s,%d,[%s]%s]", tostring(accepted), tostring(unchanged), cursor,
        table.concat(rows, ","), saved_endpoint)
    assert(actual == expected, "Unexpected computer sweep: " .. actual)
end

local function ambient(capacity)
    return sweep({
        string.format('["20.0.0.2","Middle",true,%d,"fixture-data"]', capacity),
        '["90.0.0.2","Zulu",false,6,null]',
        '["10.0.0.2","Alpha",true,6,null]',
        '["15.0.0.2",null]',
    })
end

local function assert_ambient(capacity, cursor, generated)
    local files = {fixture_file}
    if generated then files[2] = generated end
    expect(true, false, cursor, {
        row("20.0.0.2", true, capacity, #files + 1, files, {paired_log}),
        row("90.0.0.2", false, 6, 1, {}, {}),
        row("10.0.0.2", true, 6, 1, {}, {}),
    }, ambient(capacity))
end

local function default_draw_order()
    assert_ambient(20, 2960327196, plain_file("com-data-82853", 3, 1))
    assert_ambient(1, 2960327196)
    local result = sweep({
        '["20.0.0.2","Middle",false,6,null]',
        '["90.0.0.2","Zulu",true,6,null]',
        '["10.0.0.2","Alpha",true,20,"fixture-data"]',
        '["15.0.0.2",null]',
    })
    expect(true, false, 2960327196, {
        row("20.0.0.2", false, 6, 1, {}, {}),
        row("90.0.0.2", true, 6, 1, {}, {}),
        row("10.0.0.2", true, 20, 3, {fixture_file, plain_file("com-data-82853", 3, 1)}, {paired_log}),
    }, result)
    return nil
end

local log_source_inputs = {
    '["20.0.0.2","Alpha",true,6,null]',
    '["30.0.0.2",null]',
    '["10.0.0.2",null]',
}

local function assert_log_source(address)
    local log = string.format('[100,"%s"," ",1,0,"Accessed File",true]', address)
    expect(true, false, 3289488034, {
        row("20.0.0.2", true, 6, 1, {}, {log}),
    }, sweep(log_source_inputs))
end

local function log_source_address_preorder()
    assert_log_source("30.0.0.2")
    return nil
end

local function maximum_world_preorder()
    local log = '[100,"10.0.001.168"," ",1,0,"Accessed File",true]'
    local inputs = {'["20.0.0.2","Root",true,6,null]'}
    local expected = {row("20.0.0.2", true, 6, 1, {}, {log})}
    for i = 1, 511 do
        local address = string.format("10.0.%03d.%03d", i // 256, i % 256)
        inputs[i + 1] = string.format('["%s","Computer%03d",false,6,null]', address, i)
        expected[i + 1] = row(address, false, 6, 1, {}, {})
    end
    expect(true, false, 3289488034, expected, sweep(inputs))
    return nil
end

local function log_source_storage_order()
    assert_log_source("10.0.0.2")
    return nil
end

local function invalid_log_source_rolls_back()
    local inputs = {table.unpack(log_source_inputs)}
    local expected = {row("20.0.0.2", true, 6, 1, {}, {})}
    for count = 2, 3 do
        local address = "40.0.0." .. count
        inputs[#inputs + 1] = string.format('["%s","Computer%d",true,6,null]', address, count)
        expected[count] = row(address, true, 6, 1, {}, {})
        expect(false, true, seed, expected, sweep(inputs))
    end
    return nil
end

local function legacy_provider()
    assert_ambient(20, 3022830308, plain_file("custom-ambient", 3, 1))
    return nil
end

local function reverse_storage_order()
    local result = sweep({
        '["10.0.0.1","Middle",true,6,null]',
        '["10.0.0.2","Zulu",true,6,null]',
        '["10.0.0.3","Alpha",true,6,null]',
    })
    expect(true, false, 2177335513, {
        row("10.0.0.1", true, 6, 2, {plain_file("visit-907", 1, 0)}, {}),
        row("10.0.0.2", true, 6, 2, {plain_file("visit-382", 1, 0)}, {}),
        row("10.0.0.3", true, 6, 2, {plain_file("visit-636", 1, 0)}, {}),
    }, result)
    return nil
end

local function invalid_visits_roll_back()
    for count = 1, 4 do
        local inputs, expected = {}, {}
        for i = 1, count do
            local address = "10.0.0." .. i
            inputs[i] = string.format('["%s","Computer%d",true,6,null]', address, i)
            expected[i] = row(address, true, 6, 1, {}, {})
        end
        expect(false, true, seed, expected, sweep(inputs))
    end
    return nil
end

local function custom_log_fields()
    local result = sweep({
        '["20.0.0.2","Computer",true,6,null]',
        '["15.0.0.2",null]',
    })
    expect(true, false, 3022830308, {
        row("20.0.0.2", true, 6, 1, {}, {
            '[100,"15.0.0.2","Night Shift",7,2,"Sweep observation",true]',
        }),
    }, result)
    return nil
end

local function missing_log_bank()
    local result = sweep({'["20.0.0.2","Computer",true,6,null,false]'})
    expect(true, false, 3022830308, {
        row("20.0.0.2", true, 6, 2, {plain_file("log-bank-unavailable", 1, 0)}, {}),
    }, result)
    return nil
end

local function invalid_log_rolls_back_prior_append()
    for count = 2, 5 do
        local inputs, expected = {}, {}
        for i = 1, count do
            local address = "10.0.0." .. i
            inputs[i] = string.format('["%s","Computer%d",true,6,null]', address, i)
            expected[i] = row(address, true, 6, 1, {}, {})
        end
        expect(false, true, seed, expected, sweep(inputs))
    end
    return nil
end

local function custom_file_fields()
    local result = sweep({'["20.0.0.2","Computer",true,6,"fixture-data"]'})
    expect(true, false, 3022830308, {
        row("20.0.0.2", true, 6, 3, {fixture_file, '["backup-tool",2,3,1,4,5,2.25,6]'}, {}),
    }, result)
    return nil
end

local function custom_file_no_fit()
    local result = sweep({'["20.0.0.2","Computer",true,2,"fixture-data"]'})
    expect(true, false, 3022830308, {
        row("20.0.0.2", true, 2, 2, {fixture_file}, {
            '[100,"20.0.0.2"," ",1,0,"Accessed File",true]',
        }),
    }, result)
    return nil
end

local function invalid_file_rolls_back_prior_insert()
    for count = 2, 5 do
        local inputs, expected = {}, {}
        for i = 1, count do
            local address = "10.0.0." .. i
            inputs[i] = string.format('["%s","Computer%d",true,6,null]', address, i)
            expected[i] = row(address, true, 6, 1, {}, {})
        end
        expect(false, true, seed, expected, sweep(inputs))
    end
    return nil
end

local function routed_shutdown(dialed, random_seed)
    return host.computer_sweep(string.format([[
        {"date":200,"seed":%d,"dialed":"%s","hosts":[
            ["10.0.0.1","Alpha",true,6,"fixture-data",true,19],
            ["15.0.0.2",null,"10.0.0.1"]
        ]}
    ]], random_seed, dialed))
end

local disconnect_log = '[200,"127.0.0.1"," ",3,0,"Fixture disconnect",true]'

local function shutdown_routes()
    local access_log = '[200,"10.0.0.1"," ",1,0,"Accessed File",true]'
    expect(true, false, 1785431159, {
        row("10.0.0.1", false, 6, 2, {}, {disconnect_log, access_log}),
    }, routed_shutdown("10.0.0.1", 2335), "")
    expect(true, false, 1785431159, {
        row("10.0.0.1", false, 6, 2, {}, {access_log}),
    }, routed_shutdown("15.0.0.2", 2335), "15.0.0.2")
    return nil
end

local function shutdown_sequence()
    local function infected(address, name, date)
        return string.format('["%s","%s",true,6,"fixture-data",true,%d]', address, name, date)
    end

    local first = infected("10.0.0.1", "Alpha", 19)
    expect(true, false, 3022830308, {
        row("10.0.0.1", false, 6, 2, {}, {}),
    }, sweep({first}, 200))

    expect(true, false, 3022830308, {
        row("10.0.0.1", false, 6, 2, {}, {disconnect_log}),
    }, routed_shutdown("10.0.0.1", seed), "")

    for date = 15, 18 do
        expect(false, true, seed, {
            row("10.0.0.1", true, 6, 2, {fixture_file}, {}),
            row("10.0.0.2", true, 6, 2, {fixture_file}, {}),
        }, sweep({first, infected("10.0.0.2", "Zulu", date)}, 200))
    end
    return nil
end

return {
    cases = cases,
    shutdown_routes = shutdown_routes,
    shutdown_sequence = shutdown_sequence,
    default_draw_order = default_draw_order,
    log_source_address_preorder = log_source_address_preorder,
    maximum_world_preorder = maximum_world_preorder,
    log_source_storage_order = log_source_storage_order,
    invalid_log_source_rolls_back = invalid_log_source_rolls_back,
    legacy_provider = legacy_provider,
    reverse_storage_order = reverse_storage_order,
    invalid_visits_roll_back = invalid_visits_roll_back,
    custom_log_fields = custom_log_fields,
    missing_log_bank = missing_log_bank,
    invalid_log_rolls_back_prior_append = invalid_log_rolls_back_prior_append,
    custom_file_fields = custom_file_fields,
    custom_file_no_fit = custom_file_no_fit,
    invalid_file_rolls_back_prior_insert = invalid_file_rolls_back_prior_insert,
}
