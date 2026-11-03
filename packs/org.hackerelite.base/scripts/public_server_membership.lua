-- This description offers membership; registration and financial state follow later.
return {
  start = function()
    host.present("org.hackerelite.base:public-server.title",
      "org.hackerelite.base:public-server.membership.subtitle",
      "org.hackerelite.base:public-server.membership.body",
      "org.hackerelite.base:public-server.membership.cancel",
      "org.hackerelite.base:public-server.membership.cancel-tooltip",
      "org.hackerelite.base:public-server.membership.continue",
      "org.hackerelite.base:public-server.membership.continue-tooltip")
    return nil
  end,
  activate = function(action)
    if action == "cancel" then host.request_menu()
    elseif action == "continue" then host.request_registration() end
    return nil
  end
}
