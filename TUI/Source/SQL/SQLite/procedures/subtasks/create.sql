INSERT INTO SubTasks (
    title,
    parentTaskId,
    state,
	priority,
    description
)
VALUES (
    :title,
    :parentTaskId,
    :state,
	:priority,
    :description
);
