import QtQuick

TopBarForm {
    id: bar
    function focusSearch() { search.forceActiveFocus(); search.selectAll() }
    function showResults() { search.activeFocus && search.text.trim() ? results.open() : results.close() }
    page: Ui.page
    captures: Workspace.live.count("captures")

    search.onTextChanged: { results.index = 0; showResults() }
    search.onActiveFocusChanged: if (search.activeFocus) showResults()
    search.onStepped: by => results.step(by)
    search.onAccepted: results.choose(results.index)
    themeButton.onClicked: Platform.theme = Theme.dark ? "paper" : "night"
    settingsButton.onClicked: Ui.open("SettingsDialog")
    newProject.onClicked: Ui.open("ProjectDialog")

    SearchResults {
        id: results
        parent: bar.search
        query: bar.search.text
        y: bar.search.height + 6
        onChosen: { bar.search.clear(); bar.search.focus = false }
    }
}
