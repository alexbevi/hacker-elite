-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(same_selected_world, same_legacy_world, incomplete_error, unavailable_error,
                   featureless_error, storage_empty)
  assert(same_selected_world, "The replacement changed the opened world or RNG")
  assert(same_legacy_world, "A pack without the new behavior opened a different world")
  assert(incomplete_error == "New session data flow omitted required steps", incomplete_error)
  assert(unavailable_error == "New session data step is unavailable", unavailable_error)
  assert(featureless_error == "Invalid new session data contract", featureless_error)
  assert(storage_empty, "New world data preparation wrote a save")
  return nil
end

return {run = run}
