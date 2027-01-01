-- SPDX-License-Identifier: GPL-3.0-or-later

local picture = "changegateway_picture"

local function pixel()
  return host.rgb(host.bounds(picture, "x") + 10, host.bounds(picture, "y") + 10)
end

local function reload(variant)
  host.select_manifest("exchange", "thumbnail-" .. variant)
  host.key("F5", false)
end

local function run()
  local original = pixel()
  local selected = host.caption("changegateway_title 0")
  reload("replacement")
  local accepted = host.control(picture)
  assert(host.diagnostic() == "" and pixel() == 0x9b2359, "Reload did not publish the selected thumbnail")
  assert(host.caption("changegateway_title 0") == selected, "Artwork reload changed the offers")

  reload("invalid")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid gateway artwork stem"))
  assert(host.control(picture) == accepted, "Failed artwork reload replaced the accepted thumbnail field")
  host.dismiss()
  assert(pixel() == 0x9b2359, "Failed artwork reload changed the thumbnail")

  reload("original")
  assert(host.diagnostic() == "" and pixel() == original, "Restoring the bundled selector changed its artwork")
  return nil
end

return {run = run}
