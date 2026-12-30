-- SPDX-License-Identifier: GPL-3.0-or-later

local definitions = (...).progress_panel_definitions

local function compose(program)
  for _, caption in ipairs(definitions.get(program).style.captions) do
    host.require_caption(caption)
  end
  return "caption-requirements"
end

return {
  open = function() return "caption-requirements" end,
  compose = compose,
  handle = function(state) return state end,
}
