-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  for _, name in ipairs({"deadline", "density", "initial_frame"}) do
    host.test(name, "hacker-elite:voice.waveform", "")
  end
  return nil
end

local function deadline()
  assert(not host.observe("awaiting", 175.0, 100.0, 25))
  assert(not host.observe("playing", 174.9, 100.0, 25))
  return nil
end

local function density()
  for _, phase in ipairs({"awaiting", "analysing", "ready", "granted", "denied"}) do
    host.expect_draw("height", 1, 3)
    host.expect_draw("draw", 4, 4)
    host.expect_integers("sample", 1, 5)
    assert(host.observe(phase, 175.1, 100.0, 1))
  end
  for _, phase in ipairs({"recording", "playing"}) do
    host.expect_draw("height", 1, 37)
    host.expect_draw("draw", 19, 19)
    host.expect_integers("sample", 1, 40)
    host.expect_draw("height", 2, 2)
    host.expect_draw("draw", 19, 0)
    host.expect_integers("sample", 2, 0)
    assert(host.observe(phase, 250.0, 100.0, 2))
  end
  for _, phase in ipairs({"download-start", "downloading", "stored"}) do
    host.expect_draw("height", 1, 32)
    host.expect_draw("draw", 0, 0)
    host.expect_integers("sample", 1, 0)
    assert(host.observe(phase, 175.1, 100.0, 1))
  end
  return nil
end

local function initial_frame()
  for index = 1, 25 do
    host.expect_draw("draw", 39, index)
    host.expect_integers("sample", index, index)
  end
  assert(host.observe("initial", 0.0, 0.0, 25))
  return nil
end

return {cases = cases, deadline = deadline, density = density, initial_frame = initial_frame}
