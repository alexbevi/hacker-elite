-- SPDX-License-Identifier: GPL-3.0-or-later

local function admits(act, scene)
  return (act == 1 and ((scene >= 1 and scene <= 5) or scene == 7 or scene == 8)) or
    (act == 2 and scene >= 1 and scene <= 3) or (act == 3 and scene >= 1 and scene <= 4) or
    (act == 4 and scene >= 1 and scene <= 15) or (act == 5 and scene >= 1 and scene <= 7) or
    (act == 6 and scene >= 1 and scene <= 3) or (scene == 1 and (act == 12 or act == 13))
end

return {admits = admits}
