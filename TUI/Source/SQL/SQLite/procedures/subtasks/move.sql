UPDATE SubTasks
SET parentTaskId = :newId
WHERE id = :targetId;
