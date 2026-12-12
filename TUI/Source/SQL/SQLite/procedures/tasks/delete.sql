DELETE FROM SubTasks
WHERE parentTaskId = :targetId;

DELETE FROM Tasks
WHERE id = :targetId;
