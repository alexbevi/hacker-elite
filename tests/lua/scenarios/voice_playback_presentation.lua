-- SPDX-License-Identifier: GPL-3.0-or-later

local function publish(event)
  assert(host.prepare(event) and host.pending(), host.diagnostic())
  host.publish()
  assert(not host.pending())
end

local function run()
  assert(host.wave(5))
  assert(host.reload("voice-indicator-custom"), host.diagnostic())
  assert(host.caption() == "Access granted" and not host.access() and not host.can_authenticate())
  host.tick(1)
  assert(host.wave(8), "Legacy indicator changed the waveform profile")

  assert(host.prepare("matched") and host.pending(), host.diagnostic())
  assert(host.caption() == "Access granted", "Preparing playback changed the live indicator")
  host.publish()
  assert(host.caption() == "Access denied" and host.access() and host.can_authenticate())
  host.tick(1)
  assert(host.wave(12))

  local old_proof = host.proof()
  local old_control = host.control()
  assert(host.prepare("start") and host.pending())
  assert(host.reload("voice-presentation-custom"), host.diagnostic())
  assert(not host.pending() and host.control() ~= old_control and not host.proof_active(old_proof))
  host.publish()
  assert(host.wave(12) and host.can_authenticate(), "Reload or stale playback changed the retained frame or result")
  host.tick(1)
  assert(host.wave(24), "Reload did not use the selected waveform profile")

  publish("start")
  assert(host.caption() == "Access granted" and not host.access() and not host.can_authenticate())
  host.tick(1)
  assert(host.wave(8), "Start ignored the selected waveform profile")
  publish("mismatched")
  host.tick(1)
  assert(host.wave(18) and host.caption() == "Access granted" and not host.access() and not host.can_authenticate())
  publish("matched")
  assert(host.caption() == "Access denied" and host.access() and host.can_authenticate())
  host.tick(1)
  assert(host.wave(18))

  local proof, control = host.proof(), host.control()
  assert(not host.reload("voice-presentation-rejected"))
  assert(host.control() == control and host.proof() == proof and host.proof_active(proof))
  host.tick(1)
  assert(host.wave(18) and host.can_authenticate(), "Rejected reload changed the waveform profile or proof")

  assert(host.reload("voice-indicator-rejected"), host.diagnostic())
  proof, control = host.proof(), host.control()
  assert(not host.prepare("start"), "Invalid indicator was accepted")
  assert(host.control() == control and host.proof() == proof and host.proof_active(proof))
  assert(host.caption() == "Access granted" and host.can_authenticate() and host.unchanged())
  return nil
end

return {run = run}
