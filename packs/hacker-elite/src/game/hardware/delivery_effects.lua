-- SPDX-License-Identifier: GPL-3.0-or-later

local function deliver(prepare, describe, complete)
  prepare()
  if describe then describe() end
  complete()
end

return {deliver = deliver}
