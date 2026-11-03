-- Generated page 5 describes the gateway; connection is a separate operation.
return {
  start = function()
    host.present(
      "org.hackerelite.base:gateway.explanation.title",
      "org.hackerelite.base:gateway.explanation.subtitle",
      "org.hackerelite.base:gateway.explanation.body",
      "org.hackerelite.base:gateway.explanation.done",
      "org.hackerelite.base:gateway.explanation.done-tooltip",
      true)
    return nil
  end,
  activate = function()
    host.request_connection()
    return nil
  end
}
