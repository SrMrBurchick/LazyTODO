UPDATE Tasks
SET projectId = NULLIF(:newId, -1)
WHERE id = :targetId;
