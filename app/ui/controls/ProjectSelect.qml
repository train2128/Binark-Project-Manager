import QtQuick

Select {
    property string except: ""
    model: Workspace.live.list("projectsByName")
           .filter(p => p.id !== except).map(p => ({ key: p.id, title: p.name }))
}
