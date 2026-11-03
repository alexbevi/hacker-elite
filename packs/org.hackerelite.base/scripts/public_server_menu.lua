-- The public server has two accessible options; page changes create no world.
return {
  start = function()
    host.present("org.hackerelite.base:public-server.title",
      "org.hackerelite.base:public-server.menu.subtitle",
      "org.hackerelite.base:public-server.menu.about",
      "org.hackerelite.base:public-server.menu.about-tooltip",
      "org.hackerelite.base:public-server.menu.register",
      "org.hackerelite.base:public-server.menu.register-tooltip", 500, 1000)
    return nil
  end,
  activate = function(action)
    if action == "about" then host.request_about()
    elseif action == "register" then host.request_membership() end
    return nil
  end
}
