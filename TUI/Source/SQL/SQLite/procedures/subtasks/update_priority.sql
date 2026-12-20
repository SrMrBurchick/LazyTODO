UPDATE SubTask
SET priority = :newPriority
WHERE id = :targetId;
