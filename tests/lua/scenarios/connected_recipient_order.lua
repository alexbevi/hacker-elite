-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(mode)
  assert(host.cursor() == 0)
  host.close_gate()
  local gated = host.prepare()
  assert(gated == "", gated)
  host.publish()
  assert(host.unchanged() and host.cursor() == 0, "Timer equality admitted mail or a trace hop")

  host.open_gate()
  local failure = host.prepare()
  if mode == "optional-skipped" then
    assert(failure == "" and host.unchanged(), failure)
    host.publish()
    assert(host.cursor() == 1 and host.news_count() == 0, "Idle preparation changed the Player trace")
    return nil
  end
  if mode == "optional-admitted" then
    assert(failure == "World sweep evaluation failed", failure)
    assert(host.unchanged() and host.cursor() == 0, "Rejected optional preparation published a trace hop")
    return nil
  end
  if mode == "omitted-order" then
    assert(failure == "Connected world preparation omitted the recipient order", failure)
    assert(host.unchanged() and host.cursor() == 0, "Omitted recipient order published mail or a trace hop")
    return nil
  end
  if mode == "admission-refused" or mode == "rejected" then
    assert(failure ~= "" and not host.contains(failure, "incoming-private-marker"))
    if mode == "admission-refused" then
      assert(failure == "Connected tick admission declined required preparation", failure)
    end
    assert(host.unchanged() and host.cursor() == 0, "Rejected preparation published mail or a trace hop")
    return nil
  end

  assert(failure == "" and host.unchanged(), failure)
  local held = mode == "held"
  local reversed = mode == "reversed"
  local early_range = reversed and 200000 or 100000
  local late_range = reversed and 100000 or 200000
  local first = held and 0 or host.draw(early_range, early_range + 99999)
  for _ = 1, 12 do host.draw(0, 2147483647) end
  local second = host.draw(late_range, late_range + 99999)
  host.publish()
  assert(host.cursor() == 1 and host.matches_random(), "Recipient preparation changed the trace or RNG order")
  assert(host.news_count() == (held and 1 or 2) and host.news_type(1) == second)
  if not held then assert(host.news_type(2) == first) end
  assert(host.pending(true) == (held and 1 or 0) and host.pending(false) == 0)
  return nil
end

return { run = run }
