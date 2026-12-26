-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.agent-directory"
  host.test("ordering_and_fragments", target, "")
  host.test("full_snapshot", target, "")
  return nil
end

local function actor(index, handle, player)
  host.stub_index_string("handle", index, handle)
  host.stub_index_flag("player", index, player)
end

local function file(slot, title, encrypted)
  host.stub_index_string("file_title", slot, title)
  if encrypted ~= nil then
    host.stub_index_flag("file_encrypted", slot, encrypted)
  end
end

local function ordering_and_fragments()
  actor(1, "Aardvark", false)
  actor(2, "Equal", false)
  actor(3, "Zulu", false)
  actor(4, "Equal", false)
  actor(5, "éclair", false)
  actor(6, "Agent", true)

  file(1, "Copy_of_Uplink_Agent_Data +000.backup", false)
  file(2, "Uplink_Agent_Data -0.dat", true)
  file(3, "Uplink_Agent_Data +-0.dat")
  file(4, "Uplink_Agent_Data 1.dat", false)
  file(5, "Uplink_Agent_Data 3.dat", true)
  file(6, "")
  file(7, "Uplink_Agent_Data 3.bak", false)
  file(8, "Uplink_Agent_Data 6.dat", true)
  file(9, "Uplink_Agent_Data -6.dat")
  file(10, "\tFixture\v08 Uplink_Agent_Data", false)
  file(11, "Fixture 8.dat UPLINK_AGENT_DATA")
  file(12, "Uplink_Agent_Data 10.dat")
  file(13, "Uplink_Agent_Data invalid.dat")
  file(14, "Uplink_Agent_Data 99999999999999999999999999999.dat")

  host.expect_integer_string("row", 1, "encrypted")
  host.expect_integer_string("row", 6, "concealed")
  host.expect_integer_string("row", 4, "readable")
  host.expect_integer_string("row", 2, "concealed")
  host.expect_integer_string("row", 3, "encrypted")
  host.expect_integer_string("row", 5, "readable")
  host.project(6, 14)
  return nil
end

local function full_snapshot()
  local actors, files = 257, 256
  local prefix = ("a"):rep(60)
  for i = 1, actors do
    actor(i, prefix .. ("%03d"):format(actors - i), i == 1)
    host.expect_integer_string("row", actors - i + 1, i <= 26 and "readable" or "concealed")
  end
  for i = 1, files do
    file(i, "Uplink_Agent_Data 0.fixture", false)
  end
  host.project(actors, files)
  return nil
end

return { cases = cases, ordering_and_fragments = ordering_and_fragments, full_snapshot = full_snapshot }
