import QtQuick

MeetingsViewForm {
    id: v
    property string projectId
    empty: meetings.count === 0
    add.onClicked: Ui.open("MeetingDialog", { project: projectId })
    RecordModel { id: meetings; query: "meetings"; where: ({ project: v.projectId }) }
    list.model: meetings
    list.delegate: MeetingRowForm {
        required property var rec
        required property int index
        width: ListView.view.width
        day: Ui.day(rec.date)
        summary: rec.summary ?? ""
        notes: rec.notes ?? ""
        upcoming: rec.date > Ui.today()
        latest: index === 0
        tap.onTapped: Ui.open("MeetingDialog", { recordId: rec.id })
    }
}
