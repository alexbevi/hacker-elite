local prefix = "org.hackerelite.base:ui.load."
local errors = {
  unavailable = "unavailable",
  legacy_import_required = "legacy-import",
  gameplay_mismatch = "gameplay-mismatch",
  unsupported_state = "state-unavailable",
  invalid_name = "invalid-name",
  io_error = "read-failed",
  not_regular = "read-failed",
  unsupported_format = "unsupported",
  unsupported_version = "version",
  encoded_size_limit = "corrupt",
  invalid_compression = "corrupt",
  invalid_size = "corrupt",
  checksum_mismatch = "corrupt",
  invalid_fields = "corrupt",
  name_mismatch = "corrupt",
  completion_mismatch = "corrupt"
}

return {
  report = function(status, stage)
    local body = errors[status]
    if status == "ready" then
      assert(stage == 1 or stage == 2, "Unknown standalone stage")
      host.request_restore()
      return nil
    end
    assert(body, "Unknown profile load outcome")
    host.show_message(prefix .. "title", prefix .. body .. ".body")
    return nil
  end
}
