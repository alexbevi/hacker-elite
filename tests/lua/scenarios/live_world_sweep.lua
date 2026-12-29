-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(mode)
  local cursor = host.cursor()
  local failure = host.prepare()
  if mode == "admit-idle-sweep" then
    assert(failure ~= "" and host.unchanged(), "A failed idle sweep published the tick")
    return nil
  end

  assert(failure == "", failure)
  assert(not host.has_world() and host.unchanged(), "An idle sweep prepared or published world effects")
  host.publish()
  assert(host.cursor() > cursor, "The idle sweep lost clock progress")

  host.make_due()
  local expected = mode == "omit-idle-dispatch" and "World sweep omitted a required operation"
    or "Disconnected tick admission declined required world work"
  assert(host.prepare() == expected and host.unchanged(), "Required queue work was dropped")
  return nil
end

return {run = run}
