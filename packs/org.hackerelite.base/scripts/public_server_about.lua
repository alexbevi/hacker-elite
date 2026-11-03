-- Generated public-server message page; navigation does not create a world.
return {
  start = function()
    host.present(
      "org.hackerelite.base:public-server.title",
      "org.hackerelite.base:public-server.about.subtitle",
      "org.hackerelite.base:public-server.about.body",
      "org.hackerelite.base:public-server.about.ok",
      "org.hackerelite.base:public-server.about.ok-tooltip",
      2000)
    return nil
  end,
  activate = function()
    host.request_menu()
    return nil
  end
}
