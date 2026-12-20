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
