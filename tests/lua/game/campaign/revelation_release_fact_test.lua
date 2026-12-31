-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("reads_active_release_markers", "hacker-elite:world.revelation-release-fact", "")
  return nil
end

local function reads_active_release_markers()
  host.fresh_invocations()
  host.expect_count("outbreak_marker", 0)
  host.expect_count("scene_marker", 0)
  assert(not host.released())

  host.expect_count("outbreak_marker", -1)
  assert(host.released())

  host.expect_count("outbreak_marker", 0)
  host.expect_count("scene_marker", 1)
  assert(host.released())
  return nil
end

return {
  cases = cases,
  reads_active_release_markers = reads_active_release_markers,
}
