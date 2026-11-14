return {
  evaluate = function(recipient, body, contact, description, target, attached, title, file_type,
      size, encrypted, compressed, version, software_type)
    if recipient ~= contact or not host.contains(body, description) then
      return "unmatched"
    end
    if target == "ALL" then return "unsupported" end
    if not attached or title ~= target then return "missing-file" end
    if encrypted > 0 then return "encrypted-file" end
    if file_type ~= 1 or size < 6 or compressed > 0 or version < 2 or software_type ~= 0 then
      return "rejected"
    end
    return "completed"
  end
}
