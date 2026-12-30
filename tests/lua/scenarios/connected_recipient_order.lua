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
  local rejected = {
    ["admission-refused"] = "Connected tick admission declined required preparation",
    ["wrong-batch"] = "Connected sweep requested the wrong recipient batch",
    ["duplicate-batch"] = "World sweep evaluation failed",
    ["selected-sweep-failure"] = "World sweep evaluation failed",
    ["selected-sweep-invalid"] = "Invalid connected world sweep contract",
  }
  if rejected[mode] or mode == "rejected" then
    assert(failure ~= "" and not host.contains(failure, "incoming-private-marker"))
    if rejected[mode] then assert(failure == rejected[mode], failure) end
    assert(host.unchanged() and host.cursor() == 0, "Rejected preparation published mail or a trace hop")
    return nil
  end

  assert(failure == "" and host.unchanged(), failure)
  if mode == "selected-sweep-hold" then
    for _ = 1, 12 do host.draw(0, 2147483647) end
    host.publish()
    assert(host.cursor() == 1 and host.matches_random(), "The selected sweep changed Player trace progression")
    assert(host.news_count() == 0 and host.pending(true) == 1 and host.pending(false) == 1,
      "The selected rule did not hold both recipient batches")
    return nil
  end

  local fresh = mode == "fresh"
  local held = mode == "held"
  local reversed = mode == "reversed"
  local early_range = reversed and 200000 or 100000
  local late_range = reversed and 100000 or 200000
  local delivered_early = not fresh and not held
  local first = delivered_early and host.draw(early_range, early_range + 99999)
  for _ = 1, 12 do host.draw(0, 2147483647) end
  local second = mode ~= "early-only" and host.draw(late_range, late_range + 99999)
  host.publish()
  assert(host.cursor() == 1 and host.matches_random(), "Recipient preparation changed the trace or RNG order")
  if second then
    assert(host.news_count() == (delivered_early and 2 or 1) and host.news_type(1) == second)
    if delivered_early then assert(host.news_type(2) == first) end
  else
    assert(host.news_count() == 1 and host.news_type(1) == first, "The captured suffix had no mail")
  end
  if fresh then
    assert(host.legacy_pending() == 0)
  else
    assert(host.pending(true) == (held and 1 or 0) and host.pending(false) == 0)
  end
  return nil
end

return { run = run }
