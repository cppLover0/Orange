
for _, entry in ipairs(chariot.list_dir("packages")) do
    if entry.is_dir then
        require("packages." .. entry.filename)
    end
end