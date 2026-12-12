DELETE FROM SubTasks
WHERE parentTaskId IN (
    SELECT id
    FROM Tasks
    WHERE projectId = :targetId
);

DELETE FROM Tasks
WHERE projectId = :targetId;

DELETE FROM Projects
WHERE id = :targetId;
