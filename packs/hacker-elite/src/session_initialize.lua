local prefix = "org.hackerelite.base:session."
local public = "234.773.0.666"
local internic = "458.615.48.651"
local internal = "128.185.0.8"
local test = "128.185.0.4"
local bank
local computerNames = {
  [prefix .. "host.bank"] = "Uplink International Bank",
  [prefix .. "host.internal"] = "Uplink Internal Services System"
}
local function bank_number_draw()
  return (host.random(0, 0x7fffffff) * 999999) >> 31
end

return {
  initialize = function()
    host.stats(21, 1, 5, 10, 1)
    host.hardware("Gateway ALPHA       ", 1, 24)
    host.cpu(60)
    host.gateway_file("File_Copier", 2, 1, 0, 0, 1.0, 1, 14)
    host.gateway_file("File_Deleter", 2, 1, 0, 0, 1.0, 1, 15)
    host.gateway_file("Tutorial", 2, 4, 0, 0, 1.0, 10, 17)
    host.add_host("127.0.0.1", prefix .. "host.gateway", prefix .. "owner.player",
      host.gateway_coordinate("x"), host.gateway_coordinate("y"), false, 1)
    if host.defer_fixed_locations and host.defer_fixed_locations() then return nil end
    local count = host.land_count()
    local function place(address, name, owner)
      local x, y
      for attempt = 1, 33 do
        local index = host.random(0, count - 1)
        x = host.land_coordinate(index, "x")
        y = host.land_coordinate(index, "y")
        if not host.occupied(x, y, 1) then break end
      end
      host.add_host(address, prefix .. name, prefix .. owner, x, y, true, 1)
    end
    place(public, "host.public", "owner.uplink")
    place(internic, "host.internic", "owner.government")
    place(internal, "host.internal", "owner.uplink")
    place(test, "host.test", "owner.uplink")
    repeat
      local octets = {}
      for i = 1, 4 do octets[i] = string.format("%d", host.random(0, 999)) end
      bank = table.concat(octets, ".")
    until not host.has_host(bank)
    place(bank, "host.bank", "owner.uplink")
    if host.opening_bank then
      host.opening_bank(bank)
      for _, address in ipairs({test, internal, internic, public}) do host.link(address) end
    else
      local first = bank_number_draw()
      local second = bank_number_draw()
      host.account(bank, first + second, 3000, 3000)
      host.code(bank, "account")
      host.code(internal, "agent")
      for _, address in ipairs({test, internal, bank, internic, public}) do host.link(address) end
    end
    return nil
  end,
  initialize_files = function()
    if host.has_host(test) and host.remote_bank(test, 20) then
      host.remote_file(test, "Uplink test data", 1, 6, 0, 0, 1.0, 0, -1)
      host.remote_file(test, "Random file", 1, 3, 4, 1, 1.0, 0, -1)
      host.remote_file(test, "Sample program", 2, 2, 0, 0, 1.0, 0, -1)
    end
    if host.has_host(internal) and host.remote_bank(internal, 100) then
      host.remote_file(internal, "Uplink_Agent_List", 2, 2, 0, 0, 1.0, 10, -1)
      for _, part in ipairs({0, 1, 2, 3, 5, 6, 7, 8, 9}) do
        host.remote_file(internal, string.format("Uplink_Agent_Data %d.dat", part), 1, 5, 7, 0, 1.0, 0, -1)
      end
    end
    return nil
  end,
  message_sender = function(id, from, subject)
    if from == prefix .. "host.internal" then
      return computerNames[from]
    end
    if from == prefix .. "mail.welcome.from" and subject == prefix .. "mail.welcome.subject" then
      return "Uplink public access system"
    end
    return ""
  end,
  computer_name = function(name)
    return computerNames[name] or ""
  end,
  deliver = function()
    host.message(1, "PLAYER", prefix .. "mail.welcome.from", prefix .. "mail.welcome.subject", prefix .. "mail.welcome.body")
    host.message_link(1, internal, true)
    host.mission(1, 1, 1, 0, prefix .. "owner.uplink", "internal@Uplink.net",
      prefix .. "mission.test.description", prefix .. "mission.test.details", internal, "Uplink test data", "Uplink Test Data")
    host.mission_link(1, test)
    return nil
  end
}
