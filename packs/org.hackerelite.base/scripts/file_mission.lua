return {
  evaluate = function(recipient, body, contact, description, target, attached, title, file_type,
      size, encrypted, compressed, version, software_type)
    if recipient ~= contact or not host.contains(body, description) then
      return "unmatched"
    end
    if target == "ALL" then return "unsupported" end
    if not attached or title ~= target then return "missing-file" end
    if encrypted > 0 then return "encrypted-file" end
    return "completed"
  end
}
