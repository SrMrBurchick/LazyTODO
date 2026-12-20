INSERT INTO Tasks (
    title,
    projectId,
    state,
	priority,
    description
)
VALUES (
    :title,
    :projectId,
    :state,
	:priority,
    :description
);
