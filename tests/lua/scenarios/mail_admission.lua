-- SPDX-License-Identifier: GPL-3.0-or-later

local function expect_prepare(recipient, expected)
  local result = host.prepare(recipient)
  assert(result == expected, result)
  assert(host.unchanged())
end

local function run(failed)
  if failed then
    expect_prepare("PLAYER", "Mail admission rule failed")
    return nil
  end

  expect_prepare("Agent", "Mail admission declined by the selected rule")
  expect_prepare("unknown@example", "Invalid mail admission disposition")
  local inbox = host.inbox_count()
  expect_prepare("internal@Uplink.net", "bounce")
  host.publish()
  assert(host.inbox_count() == inbox + 1 and host.queue_count() == 0)
  assert(host.sender() == "MAIL SERVER" and host.body() == "Original body")
  assert(host.draft_empty() and host.disk_unchanged() and host.roundtrip())
  return nil
end

return { run = run }
