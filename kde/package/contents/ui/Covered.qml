import QtQuick
import org.kde.taskmanager as TaskManager

// covered: c'e' una finestra ingrandita o a schermo intero su questo schermo e su questo desktop virtuale
Item {
    id: root
    property bool covered: false
    function check() {
        let c = false;
        for (let i = 0; i < tasks.count && !c; i++) {
            const m = tasks.index(i, 0);
            c = !tasks.data(m, TaskManager.AbstractTasksModel.IsMinimized) && (tasks.data(m, TaskManager.AbstractTasksModel.IsMaximized) || tasks.data(m, TaskManager.AbstractTasksModel.IsFullScreen));
        }
        covered = c;
    }
    TaskManager.VirtualDesktopInfo { id: desktops }
    TaskManager.ActivityInfo { id: activities }
    TaskManager.TasksModel {
        id: tasks
        groupMode: TaskManager.TasksModel.GroupDisabled
        filterByScreen: true; filterByVirtualDesktop: true; filterByActivity: true
        virtualDesktop: desktops.currentDesktop
        activity: activities.currentActivity
        screenGeometry: { const p = root.mapToGlobal(0, 0); return Qt.rect(p.x, p.y, root.width, root.height); }
        onDataChanged: Qt.callLater(root.check)
        onCountChanged: Qt.callLater(root.check)
    }
}
