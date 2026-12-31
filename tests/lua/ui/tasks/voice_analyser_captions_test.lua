-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("transitions", "hacker-elite:voice-analyser-captions", "")
  host.test("recipe_requirements", "hacker-elite:voice-analyser-captions", "")
  return nil
end

local function transitions()
  local select_caption = host.voice_analyser_caption
  assert(select_caption(1.0, "", "awaiting", 0, 0) == "awaiting-voice")
  assert(select_caption(2.0, "", "awaiting", 0, 0) == "awaiting-data")
  assert(select_caption(2.0, "recording", "awaiting", 1, 0) == "awaiting-voice")
  assert(select_caption(2.0, "awaiting", "awaiting", 1, 0) == "")
  assert(select_caption(2.0, "awaiting", "download-start", 0, 0) == "")
  assert(select_caption(2.0, "download-start", "downloading", 1, 0) == "downloading")
  assert(select_caption(2.0, "downloading", "downloading", 1, 0) == "downloading")
  assert(select_caption(2.0, "downloading", "downloading", 0, 0) == "")
  assert(select_caption(2.0, "downloading", "ready", 1, 99) == "downloaded")
  assert(select_caption(2.0, "analysing", "ready", 1, 0) == "analysed")
  assert(select_caption(2.0, "playing", "ready", 1, 0) == "played")
  assert(select_caption(2.0, "stored", "ready", 1, 0) == "")
  return nil
end

local function recipe_requirements()
  for _, recipe in ipairs({
    "awaiting-voice", "awaiting-data", "recording", "analysing", "analysed",
    "playing", "played", "downloading", "downloaded",
  }) do
    host.expect_text("require_caption", recipe)
  end
  assert(host.layout("compose", "") == "caption-requirements")
  return nil
end

return {cases = cases, transitions = transitions, recipe_requirements = recipe_requirements}
