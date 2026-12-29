-- SPDX-License-Identifier: GPL-3.0-or-later

local function check_claims(narrow)
  assert(host.claim_id(1) == host.mission_id(1))
  assert(host.claim_text(1) == "Previously captured résumé")
  assert(host.claim_count() == (narrow and 2 or 3))
  if not narrow then
    assert(host.claim_id(2) == host.mission_id(2))
    assert(host.claim_text(2) == "Description de la mission")
  end
  local last = host.claim_count()
  assert(host.claim_id(last) == host.mission_id(3))
  assert(host.claim_text(last) == "Description de la mission")
end

local function run(provider)
  local result = host.prepare()
  assert(host.unchanged())

  if provider == "duplicate-claim-capture" or provider == "invalid-claim-capture" then
    assert(result == "Mail claim capture failed", result)
    return nil
  end

  assert(result == "queued", result)
  local narrow = provider == "narrow-claim-capture"
  check_claims(narrow)
  host.publish_and_reload()
  check_claims(narrow)
  return nil
end

return { run = run }
