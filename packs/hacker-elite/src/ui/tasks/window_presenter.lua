-- SPDX-License-Identifier: GPL-3.0-or-later

local adapters = (...).task_presenter_adapters

local function select_presenter(_, _, _, kind)
  return adapters.for_kind(kind)
end

return { select = select_presenter }
