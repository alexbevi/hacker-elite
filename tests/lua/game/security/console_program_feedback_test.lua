-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.console-program-feedback"

local function cases()
  for _, name in ipairs({"faith", "tracer", "other"}) do
    host.test(name, target, "")
  end
  return nil
end

local function faith()
  assert(host.describe("faith", false, 0.0) == "faith-succeeded")
  assert(host.describe("faith", false, 1.5) == "faith-failed")
  assert(host.describe("faith", false, -1.0) == "applied")
  return nil
end

local function tracer()
  assert(host.describe("revelationtracer", true, 0.0) == "tracer-installed")
  assert(host.describe("revelationtracer", false, 0.0) == "applied")
  assert(host.describe("custom-program", true, 2.0) == "tracer-installed")
  return nil
end

local function other()
  assert(host.describe("calibration probe", false, 0.0) == "applied")
  assert(host.describe("revelation", false, 1.5) == "applied")
  return nil
end

return { cases = cases, faith = faith, tracer = tracer, other = other }
