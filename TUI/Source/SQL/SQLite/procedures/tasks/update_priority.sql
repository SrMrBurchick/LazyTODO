UPDATE Task
SET priority = :newPriority
WHERE id = :targetId;
