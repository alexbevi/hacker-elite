-- SPDX-License-Identifier: GPL-3.0-or-later

local function finish(at_checkpoint, first_sweep, selected_gateway, public_route_opened)
  host.warm_up()
  if at_checkpoint then
    if first_sweep then
      host.check_first_sweep()
    end
    host.register_player()
    if selected_gateway then
      host.place_selected_gateway()
    end
    if public_route_opened then
      host.close_opening_route()
    end
  end
  return nil
end

return {finish = finish}
