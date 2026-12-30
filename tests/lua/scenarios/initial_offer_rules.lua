-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.empty_storage())
  local failure = host.open("opening-offer-foreign")
  assert(host.contains(failure, "Unavailable initial mission rule"), failure)
  assert(host.empty_storage())
  failure = host.open("opening-offer-contact-error")
  assert(host.contains(failure, "Opening Contact failed"), failure)
  assert(host.empty_storage())

  local result = host.open("opening-offer-rules")
  assert(result == "", result)
  assert(host.empty_storage())
  local title = "Opening survey"
  local offer = host.offer(title)
  assert(offer == "1 777 809", "Unexpected saved offer facts: " .. offer)
  assert(host.target_has_file(title), "The offer target does not contain its generated file")

  host.publish()
  assert(not host.empty_storage())
  host.reopen("")
  assert(host.offer(title) == offer and host.target_has_file(title))
  assert(host.same_saved_board())
  host.reopen("opening-offer-restore")
  assert(host.offer(title) == offer and host.target_has_file(title))
  assert(host.same_saved_board())
  return nil
end

return {run = run}
