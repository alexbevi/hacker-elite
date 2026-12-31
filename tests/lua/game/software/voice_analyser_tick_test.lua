-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("routes", "hacker-elite:voice.analyser-tick", "")
  return nil
end

local function routes()
  assert(host.choose("awaiting") == "phone")
  assert(host.choose("recording") == "phone")
  assert(host.choose("analysing") == "timed")
  assert(host.choose("ready") == "idle")
  assert(host.choose("playing") == "timed")
  assert(host.choose("download-start") == "download")
  assert(host.choose("downloading") == "download")
  assert(host.choose("stored") == "ready")
  return nil
end

return {cases = cases, routes = routes}
