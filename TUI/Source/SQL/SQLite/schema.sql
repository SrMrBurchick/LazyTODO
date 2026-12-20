--- PRAGMA foreign_keys = ON;

-- EState:
-- 0 = TODO
-- 1 = InProgress
-- 2 = Completed

-- EPriority:
-- 0 = Normal
-- 1 = High

-- ESchedulingType:
-- 0 = Periodic
-- 1 = Delayed

-- ESchedulingPolicy:
-- 0 = SkipMissed
-- 1 = KeepUntilComplete

-- EPeriodType:
-- 0 = Day
-- 1 = Week
-- 2 = Month
-- 3 = Year

CREATE TABLE IF NOT EXISTS "Projects" (
	"id" INTEGER NOT NULL,
	"title" TEXT NOT NULL,
	"description" TEXT NOT NULL,
	"priority" INTEGER NOT NULL DEFAULT 0,
	PRIMARY KEY("id")
);

CREATE TABLE IF NOT EXISTS "Tasks" (
	"id" INTEGER NOT NULL,
	"title" TEXT NOT NULL,
	"description" TEXT NOT NULL,
	"projectId" INTEGER,
	"state" INTEGER NOT NULL DEFAULT 0,
	"priority" INTEGER NOT NULL DEFAULT 0,
	PRIMARY KEY("id")
);

CREATE INDEX IF NOT EXISTS "[object Object]"
ON "Tasks" ("projectId");
CREATE TABLE IF NOT EXISTS "SubTasks" (
	"id" INTEGER NOT NULL,
	"title" TEXT NOT NULL,
	"description" TEXT NOT NULL,
	"parentTaskId" INTEGER NOT NULL,
	"state" INTEGER NOT NULL DEFAULT 0,
	"priority" INTEGER NOT NULL DEFAULT 0,
	PRIMARY KEY("id"),
	FOREIGN KEY ("parentTaskId") REFERENCES "Tasks"("id")
	ON UPDATE NO ACTION ON DELETE NO ACTION
);

CREATE INDEX IF NOT EXISTS "[object Object]"
ON "SubTasks" ("parentTaskId");
CREATE TABLE IF NOT EXISTS "ScheduledTasks" (
	"id" INTEGER NOT NULL,
	"title" TEXT NOT NULL,
	"description" TEXT NOT NULL,
	"state" INTEGER NOT NULL DEFAULT 0,
	"priority" INTEGER NOT NULL DEFAULT 0,
	"type" INTEGER NOT NULL,
	"policy" INTEGER NOT NULL DEFAULT 0,
	PRIMARY KEY("id")
);

CREATE INDEX IF NOT EXISTS "[object Object]"
ON "ScheduledTasks" ("type");
CREATE TABLE IF NOT EXISTS "DelayedTasks" (
	"id" INTEGER NOT NULL,
	"date" TEXT NOT NULL,
	"preferredTime" TEXT NOT NULL,
	PRIMARY KEY("id"),
	FOREIGN KEY ("id") REFERENCES "ScheduledTasks"("id")
	ON UPDATE NO ACTION ON DELETE NO ACTION
);

CREATE INDEX IF NOT EXISTS "[object Object]"
ON "DelayedTasks" ("date");
CREATE TABLE IF NOT EXISTS "PeriodicTasks" (
	"id" INTEGER NOT NULL,
	"totalCount" INTEGER NOT NULL DEFAULT 0,
	"missedCount" INTEGER NOT NULL DEFAULT 0,
	"lastProcessedDate" TEXT NOT NULL,
	PRIMARY KEY("id"),
	FOREIGN KEY ("id") REFERENCES "ScheduledTasks"("id")
	ON UPDATE NO ACTION ON DELETE NO ACTION
);

CREATE TABLE IF NOT EXISTS "Periods" (
	"id" INTEGER NOT NULL,
	"type" INTEGER NOT NULL,
	"date" TEXT NOT NULL,
	"preferredTime" TEXT NOT NULL,
	"taskId" INTEGER NOT NULL,
	PRIMARY KEY("id"),
	FOREIGN KEY ("taskId") REFERENCES "PeriodicTasks"("id")
	ON UPDATE NO ACTION ON DELETE NO ACTION
);

CREATE TABLE IF NOT EXISTS "TimeSessions" (
	"id" INTEGER NOT NULL,
	"taskId" INTEGER NOT NULL,
	"startTime" INTEGER NOT NULL,
	"endTime" INTEGER NOT NULL,
	PRIMARY KEY("id"),
	FOREIGN KEY ("taskId") REFERENCES "PeriodicTasks"("id")
	ON UPDATE NO ACTION ON DELETE NO ACTION
);

CREATE INDEX IF NOT EXISTS "[object Object]"
ON "TimeSessions" ("taskId", "startTime");


CREATE VIEW IF NOT EXISTS v_GetNonProjectTasks AS
    SELECT * FROM Tasks AS t
    WHERE t.projectId IS NULL;

CREATE VIEW IF NOT EXISTS v_GetProjectsTasks AS
    SELECT * FROM Tasks AS t
    WHERE t.projectId IS NOT NULL;

CREATE VIEW IF NOT EXISTS v_GetSubTasks AS
    SELECT * FROM SubTasks;

CREATE VIEW IF NOT EXISTS v_GetProjects AS
    SELECT * FROM Projects;

-- ============================================
-- Scheduled Tasks
-- ============================================

CREATE VIEW IF NOT EXISTS v_GetScheduledTasks AS
    SELECT *
    FROM ScheduledTasks;


-- ============================================
-- Delayed Tasks
-- ============================================

CREATE VIEW IF NOT EXISTS v_GetDelayedTasks AS
    SELECT
        st.id,
        st.title,
        st.description,
        st.state,
        st.priority,
        st.type,
        st.policy,
        dt.date,
        dt.preferredTime
    FROM ScheduledTasks AS st
    INNER JOIN DelayedTasks AS dt
        ON dt.id = st.id
    WHERE st.type = 1;


-- ============================================
-- Periodic Tasks
-- ============================================

CREATE VIEW IF NOT EXISTS v_GetPeriodicTasks AS
    SELECT
        st.id,
        st.title,
        st.description,
        st.state,
        st.priority,
        st.type,
        st.policy,
        pt.totalCount,
        pt.missedCount,
        pt.lastProcessedDate
    FROM ScheduledTasks AS st
    INNER JOIN PeriodicTasks AS pt
        ON pt.id = st.id
    WHERE st.type = 0;


-- ============================================
-- Periods
-- ============================================

CREATE VIEW IF NOT EXISTS v_GetPeriods AS
    SELECT *
    FROM Periods;


-- ============================================
-- Time Sessions
-- ============================================

CREATE VIEW IF NOT EXISTS v_GetTimeSessions AS
    SELECT *
    FROM TimeSessions;
