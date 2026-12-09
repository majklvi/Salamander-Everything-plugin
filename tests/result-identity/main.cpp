#include "test_host.h"
#include "search.h"

#include <iostream>

namespace {
#ifdef EVERYTHING_SEARCH_CLASSIC_HOST
constexpr bool classicHost = true;
#else
constexpr bool classicHost = false;
#endif
TestHost testHost;
SearchKey submitted{};
std::wstring submittedText;
SearchHit opened;
CPluginFSInterfaceAbstract* editorFocus = nullptr;
bool simulateDiskNavigation = false;
}

// Compile the actual adapter against the simulated panel. This limits the
// stand-in to the SDK methods used here, without introducing a shipping hook.
#define gGeneral (&testHost)
#include "../../src/result_listing.cpp"
#include "../../src/filesystem.cpp"
#undef gGeneral

const std::vector<EverythingFilter>& FilterCatalog() {
    static const std::vector<EverythingFilter> filters{{L"Documents", L"ext:pdf | ext:txt"}};
    return filters;
}

HINSTANCE gInstance = GetModuleHandleW(nullptr);
HWND layoutWindow = nullptr;
int scrollPosition = -1;
int ResultScrollPosition(CPluginFSInterfaceAbstract*) { return scrollPosition; }
void RestoreResultScroll(CPluginFSInterfaceAbstract*, int position) { scrollPosition = position; }
HWND ResultLayoutWindow(BOOL) { return layoutWindow; }
void ForgetEditorFS(CPluginFSInterfaceAbstract*) {}
void ShowEditorForActivePanel() { editorFocus = testHost.GetPanelPluginFS(PANEL_SOURCE); }
void ScheduleEditorSync() {}
void SubmitSearch(SearchKey key, const std::wstring& text) { submitted = key; submittedText = text; }
void CancelSearch(std::uint64_t) {}
void SimulatePanelDeparture() {
    BOOL detach = FALSE;
    auto* fs = testHost.active;
    fs->TryCloseOrDetach(FALSE, TRUE, detach, FSTRYCLOSE_CHANGEPATH);
    if (!detach) throw std::runtime_error("Folder navigation closed the search");
    testHost.active = nullptr;
    testHost.listing = nullptr;
    fs->Event(FSE_DETACHED, PANEL_LEFT);
}

void OpenResult(int, const SearchHit& hit) {
    opened = hit;
    if (simulateDiskNavigation && hit.directory) SimulatePanelDeparture();
}

void RevealResult(int, const SearchHit& hit) {
    opened = hit;
    SimulatePanelDeparture();
}

namespace {
std::vector<SearchHit> operationHits;
ResultOperation lastOperation{};
}
void ViewResult(HWND, CSalamanderForViewFileOnFSAbstract*, const SearchHit& hit,
                int, const CFileData*, int&) { operationHits = {hit}; }
void ReleaseResultViewerSource(int&) {}
bool OperateOnResults(HWND, ResultOperation operation, const std::vector<SearchHit>& hits, const char*) {
    operationHits = hits;
    lastOperation = operation;
    return !hits.empty();
}
void ResultContextMenu(HWND, int, int, const std::vector<SearchHit>& hits) { operationHits = hits; }
BOOL ForwardResultMenuMessage(UINT, WPARAM, LPARAM, LRESULT*) { return FALSE; }

namespace {
void Check(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
    std::cout << "PASS " << message << '\n';
}

bool DisplaysRocket(const std::string& shown)
{
    if (shown.find("[U+1F680]") != std::string::npos) return true;
    wchar_t decoded[MAX_PATH]{};
    return MultiByteToWideChar(CP_ACP, 0, shown.c_str(), -1, decoded, MAX_PATH) &&
           std::wstring_view(decoded).find(L"🚀") != std::wstring_view::npos;
}

void CheckChangeDriveItem()
{
    auto* provider = GetFilesystemProvider();
    // Alt+F2 activates the right panel before invoking the FS drive command.
    testHost.sourceSide = PANEL_RIGHT;
    provider->ExecuteChangeDriveMenuItem(PANEL_SOURCE);
    auto* right = testHost.active;
    Check(IsResultsFS(right) && editorFocus == right && !testHost.inactive,
          "the Change Drive command opens and focuses the search in the selected panel");
    SetQuery(right, L"right query");
    editorFocus = nullptr;
    provider->ExecuteChangeDriveMenuItem(PANEL_LEFT);
    auto* left = testHost.inactive;
    Check(IsResultsFS(left) && left != right && !editorFocus && GetQuery(right) == L"right query",
          "a separate Drive bar opens its own search and leaves the source panel alone");
    SetQuery(left, L"left query");
    provider->ExecuteChangeDriveMenuItem(PANEL_LEFT);
    provider->ExecuteChangeDriveMenuItem(PANEL_RIGHT);
    Check(GetQuery(left) == L"left query" && GetQuery(right) == L"right query" && editorFocus == right,
          "reopening either Drive bar item retains its panel's query");
    provider->CloseFS(right);
    provider->CloseFS(left);
    testHost.active = testHost.inactive = editorFocus = nullptr;
    testHost.sourceSide = PANEL_LEFT;
}

void RunChecks()
{
    auto* provider = GetFilesystemProvider();
    auto* fs = provider->OpenFS("everything", 0);
    if (!fs) throw std::runtime_error("OpenFS failed");
    testHost.active = fs;
    Check((fs->GetSupportedServices() & FS_SERVICE_OPENACTIVEFOLDER) != 0,
          "Shift+F3 is available in the result panel");
    fs->OpenActiveFolder("everything", nullptr);
    Check(testHost.postedCommand == openContainingFolder, "Shift+F3 posts the containing-folder command");

    const SearchHit alpha{L"report.pdf", LR"(C:\Alpha\report.pdf)", false};
    const SearchHit beta{L"report.pdf", LR"(C:\Beta\report.pdf)", false};
    const std::wstring segment(140, L'x');
    const SearchHit unicode{L"漢字🚀.txt", L"C:\\" + segment + L"\\" + segment + L"\\漢字🚀.txt", false};
    SetQuery(fs, L"report");
    DeliverSearchReply({submitted, SearchState::Ready, {alpha, beta, unicode}, 400});
    TestDirectory original;
    testHost.Publish(original);
    RestoreResultSelection();

    Check(std::strcmp(original.files[0].Name, original.files[1].Name) == 0,
          "duplicate basenames remain equal on screen");
    SearchHit hit;
    Check(GetResultHit(fs, &original.files[0], hit) && hit.path == alpha.path,
          "first duplicate retains its full path");
    provider->ExecuteOnFS(PANEL_LEFT, fs, "everything", 0, original.files[1], 0);
    Check(opened.path == beta.path, "native ExecuteOnFS dispatches the second duplicate's own full path");
    Check(GetResultHit(fs, &original.files[2], hit) && hit.path == unicode.path && hit.path.size() > MAX_PATH,
          "long Unicode hit round-trips its exact UTF-16 path");
    Check(DisplaysRocket(original.files[2].Name),
          "supplementary character survives display conversion or has an explicit Unicode escape");
    const auto& oldBeta = *reinterpret_cast<const ResultRow*>(original.files[1].PluginData);
    Check(oldBeta.displayParent == R"(C:\Beta)", "Parent folder preserves the indexed parent");
    char line[1000]{};
    int hotCount = 0;
    CQuadWord size{};
    const bool hasStatus = original.data->GetInfoLineContent(PANEL_LEFT, nullptr, FALSE, 0, 0, FALSE,
                                                             size, line, nullptr, hotCount) != FALSE;
    Check(hasStatus && std::string_view(line).find("3 of 400 results") != std::string_view::npos,
          "status reports loaded and total counts");

    original.files[0].Selected = original.files[1].Selected = TRUE;
    fs->ContextMenu("everything", nullptr, 0, 0, fscmItemsInPanel, PANEL_LEFT, 2, 0);
    Check(operationHits.size() == 2 && operationHits[0].path == alpha.path && operationHits[1].path == beta.path,
          "multi-selection menu receives both namesakes with their own paths");
    BOOL cancelled = FALSE;
    Check(!fs->Delete("everything", 1, nullptr, PANEL_LEFT, 2, 0, cancelled) && !cancelled,
          "delete uses the host confirmation for the exact selection");
    original.files[0].Selected = original.files[1].Selected = FALSE;
    original.files[2].Selected = TRUE;
    Check(fs->Delete("everything", 2, nullptr, PANEL_LEFT, 1, 0, cancelled) && !cancelled &&
          lastOperation == ResultOperation::Delete && operationHits.size() == 2 &&
          operationHits[0].path == alpha.path && operationHits[1].path == beta.path,
          "confirmed delete retains both original paths after the selection changes");
    original.files[2].Selected = FALSE;
    fs->ViewFile("everything", nullptr, nullptr, original.files[1]);
    Check(operationHits.size() == 1 && operationHits[0].path == beta.path, "view receives only the focused namesake");

    // Beta was marked on page one. After reversal it moves to row zero. The
    // legacy basename merge put the mark and caret on Alpha at the old index.
    testHost.caret = 1;
    original.files[1].Selected = TRUE;
    SetResultSort(fs, 2);
    Check(!GetResultHit(fs, &original.files[1], hit), "a stale visible row cannot launch during requery");
    Check(oldBeta.hit.path == beta.path, "the previous listing keeps its backing page alive");
    DeliverSearchReply({submitted, SearchState::Ready, {beta, alpha}, 2});
    TestDirectory reversed;
    testHost.Publish(reversed);
    testHost.caret = 1;
    reversed.files[1].Selected = TRUE;
    RestoreResultSelection();
    Check(testHost.caret == 0 && reversed.files[0].Selected && !reversed.files[1].Selected,
          "after reordering, caret and selection follow Beta despite the host's basename merge");

    TestDirectory refresh;
    scrollPosition = 1; // Alpha is at the top of the viewport; the caret remains on Beta above it.
    testHost.Publish(refresh);
    scrollPosition = 0;
    testHost.caret = 1;
    refresh.files[1].Selected = TRUE;
    RestoreResultSelection();
    Check(testHost.caret == 0 && refresh.files[0].Selected && !refresh.files[1].Selected,
          "manual refresh restores the exact file after a basename merge");
    Check(scrollPosition == 1, "refresh restores the visible row independently of the offscreen caret");
    scrollPosition = -1;

    RevealFocusedResult(PANEL_LEFT);
    Check(!testHost.active && opened.path == beta.path, "revealing the focused file suspends its search");
    testHost.active = fs;
    TestDirectory returning;
    testHost.Publish(returning);
    fs->Event(FSE_ATTACHED, PANEL_LEFT);
    Check(submittedText == L"report", "Back after reveal restores the original query");
    DeliverSearchReply({submitted, SearchState::Ready, {alpha, beta}, 2});
    TestDirectory afterReveal;
    testHost.Publish(afterReveal);
    RestoreResultSelection();
    Check(testHost.caret == 1 && afterReveal.files[1].Selected && !afterReveal.files[0].Selected,
          "Back after reveal restores the focused file and its mark by full path after reordering");

    SetQuery(fs, L"Alpha");
    DeliverSearchReply({submitted, SearchState::Ready, {alpha}, 1});
    TestDirectory onlyAlpha;
    testHost.Publish(onlyAlpha);
    onlyAlpha.files[0].Selected = TRUE;
    RestoreResultSelection();
    Check(!onlyAlpha.files[0].Selected, "absent Beta selection cannot migrate to its surviving namesake");

    SetResultSort(fs, 1);
    const SearchHit oldDirectory{L"item", LR"(C:\Alpha\item)", true};
    const SearchHit otherDirectory{L"item", LR"(C:\Beta\item)", true};
    const SearchHit replacement{oldDirectory.name, oldDirectory.path, false};
    SetQuery(fs, L"item");
    DeliverSearchReply({submitted, SearchState::Ready, {oldDirectory, otherDirectory}, 2});
    TestDirectory beforeEnter;
    testHost.Publish(beforeEnter);
    RestoreResultSelection();
    testHost.caret = 1;
    simulateDiskNavigation = true;
    provider->ExecuteOnFS(PANEL_LEFT, fs, "everything", 0, beforeEnter.dirs[1], 1);
    simulateDiskNavigation = false;
    Check(!testHost.active && !RefreshOpenSearches(), "entering a folder suspends its search");
    TestDirectory attaching;
    testHost.active = fs;
    testHost.Publish(attaching);
    fs->Event(FSE_ATTACHED, PANEL_LEFT);
    Check(submittedText == L"item", "history reattaches the original query");
    DeliverSearchReply({submitted, SearchState::Ready, {oldDirectory, otherDirectory}, 2});
    TestDirectory asDirectory;
    testHost.Publish(asDirectory);
    RestoreResultSelection();
    Check(testHost.caret == 1 && !asDirectory.dirs[1].Selected,
          "Back focuses the exact folder among namesakes without marking it");
    testHost.caret = 0;
    asDirectory.dirs[0].Selected = TRUE;
    SetQuery(fs, L"exact:item");
    DeliverSearchReply({submitted, SearchState::Ready, {replacement}, 1});
    TestDirectory asFile;
    testHost.Publish(asFile);
    asFile.files[0].Selected = TRUE;
    RestoreResultSelection();
    Check(!asFile.files[0].Selected, "directory replaced by a file at the same path loses its prior mark");

    SetResultSort(fs, mostOpenedSort);
    Check(submitted.sort == mostOpenedSort && submitted.limit == 200, "rank is requested from Everything");
    DeliverSearchReply({submitted, SearchState::Ready, {beta, oldDirectory, alpha}, 605});
    TestDirectory ranked;
    testHost.Publish(ranked);
    testHost.caret = 2;
    RestoreResultSelection();
    Check(testHost.caret == 0 && ranked.files.size() == 3 && ranked.dirs.empty() &&
          std::string_view(ranked.files[0].Name) == "001  report.pdf",
          "ranked page starts at the first SDK hit and keeps one group");
    testHost.panelFilter = true;
    TestDirectory masked;
    testHost.Publish(masked);
    Check((masked.validData & VALID_DATA_EXTENSION) && std::string_view(masked.files[0].Ext) == "pdf" &&
          std::string_view(masked.files[0].Name) == "report.pdf" && HasFilteredRanks(masked.data),
          "ranked native filter receives the exact basename and extension");
    if constexpr (classicHost) {
        TestView rankedView;
        masked.data->SetupView(TRUE, &rankedView, nullptr, nullptr);
        const size_t rank = rankedView.columns.size() - 1;
        Check(!std::strcmp(rankedView.columns[rank].Name, "Rank") && !rankedView.columns[rank].SupportSorting &&
              rankedView.Cell(rank, masked.files[0]) == "1" && rankedView.Cell(rank, masked.files[2]) == "3",
              "filtered classic rows expose their original Everything rank in a separate column");
    }
    testHost.panelFilter = false;
    testHost.listing = &ranked;
    provider->ExecuteOnFS(PANEL_LEFT, fs, "everything", 0, ranked.files[1], 0);
    Check(opened.directory && opened.path == oldDirectory.path, "ranked folder keeps its directory action");

    RefreshOpenSearches();
    const auto firstPoll = submitted;
    RefreshOpenSearches();
    Check(submitted == firstPoll && GetResultHit(fs, &ranked.files[0], hit),
          "background refresh keeps rows usable and coalesces overlapping checks");
    DeliverSearchReply({firstPoll, SearchState::Ready, {beta, oldDirectory, alpha}, 605});
    Check(GetResultHit(fs, &ranked.files[0], hit), "unchanged index reply preserves the live listing");
    RefreshOpenSearches();
    DeliverSearchReply({submitted, SearchState::Ready, {}, 0});
    TestDirectory afterDelete;
    testHost.Publish(afterDelete);
    Check(afterDelete.files.empty() && afterDelete.dirs.empty() && IsListingCurrent(fs),
          "a later index update clears the deleted results without a query edit");
    RefreshOpenSearches();
    const auto obsolete = submitted;
    SetQuery(fs, L"new query");
    DeliverSearchReply({obsolete, SearchState::Ready, {alpha}, 1});
    Check(!IsListingCurrent(fs), "late background reply cannot replace a newly typed query");

    SetQuery(fs, L"alpha | beta");
    SetEverythingFilter(fs, {L"Documents", L"ext:pdf | ext:txt"});
    Check(submittedText == L"<alpha | beta> <ext:pdf | ext:txt>" && GetQuery(fs) == L"alpha | beta",
          "saved filter intersects the complete query and leaves editor text intact");
    SetQuery(fs, L"");
    Check(submittedText == L"ext:pdf | ext:txt", "a filter works with an empty query");
    RefreshSourceSettings();
    Check(submittedText == L"ext:pdf | ext:txt", "refresh retains the saved filter");
    char filterPath[MAX_PATH]{};
    Check(fs->GetCurrentPath(filterPath) && std::string_view(filterPath) == "\\Documents" &&
          fs->IsCurrentPath(0, 0, filterPath), "active filter is visible in the panel path");
    SetQuery(fs, L"next");
    SetEverythingFilter(fs, {});
    Check(submittedText == L"next", "switching back to native filters restores the typed query");
    const auto oldLimit = submitted;
    configuredResultLimit = 0;
    RefreshSourceSettings();
    Check(submitted.limit == 0 && submitted.generation > oldLimit.generation,
          "removing the cap resubmits an open search");
    DeliverSearchReply({oldLimit, SearchState::Ready, {alpha}, 1});
    Check(!IsListingCurrent(fs), "changing the cap rejects the old page");
    configuredResultLimit = defaultResultLimit;
    provider->CloseFS(fs);
    testHost.active = nullptr;
    testHost.listing = nullptr;
}

void CheckMetadata()
{
    auto* provider = GetFilesystemProvider();
    auto* fs = provider->OpenFS("everything", 0);
    if (!fs) throw std::runtime_error("OpenFS failed");
    testHost.active = fs;
    SetQuery(fs, L"metadata");
    const SearchKey first = submitted;
    TestDirectory initial;
    testHost.Publish(initial);
    TestView view;
    initial.data->SetupView(TRUE, &view, nullptr, nullptr);
    Check(first.metadataColumns == (ColumnSize | ColumnModified | ColumnParent) && view.columns.size() == 4 &&
          view.columns[1].ID == COLUMN_ID_SIZE && view.columns[2].ID == COLUMN_ID_DATE &&
          !strcmp(view.columns[3].Name, "Parent folder"), "default results include size, modification date and parent folder");

    SetVisibleMetadataColumns(allMetadataColumns);
    const SearchKey all = submitted;
    DeliverSearchReply({first, SearchState::Ready, {{L"stale", LR"(C:\stale)", false}}, 1});
    TestDirectory waiting;
    testHost.Publish(waiting);
    Check(all.instance == first.instance && all.generation > first.generation &&
          all.metadataColumns == allMetadataColumns && waiting.files.empty() && !IsListingCurrent(fs),
          "changing columns rejects a pending completion for the old mask");

    SYSTEMTIME local{}, utc{};
    local.wYear = 2024; local.wMonth = 11; local.wDay = 5;
    local.wHour = 12; local.wMinute = 34; local.wSecond = 56; local.wMilliseconds = 789;
    FILETIME ft{};
    if (!TzSpecificLocalTimeToSystemTimeEx(nullptr, &local, &utc) || !SystemTimeToFileTime(&utc, &ft))
        throw std::runtime_error("Cannot create time-zone-adjusted fixture");
    const std::uint64_t ticks = (std::uint64_t{ft.dwHighDateTime} << 32) | ft.dwLowDateTime;
    constexpr std::uint64_t minute = 60ull * 10000000;
    SearchHit full{L"sample.pdf", LR"(C:\meta\sample.pdf)", false};
    full.size = (1ull << 32) + 1;
    full.modified = ticks;
    full.created = ticks - minute;
    full.accessed = ticks + minute;
    full.attributes = FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_ARCHIVE | 0x80000000u;
    full.extension = L"pdf";
    full.fileList = LR"(C:\lists\sample.efu)";
    full.runCount = 3;
    full.dateRun = ticks + 2 * minute;
    full.recentlyChanged = ticks + 3 * minute;
    SearchHit zero{L"empty", LR"(C:\meta\empty)", false};
    zero.size = 0;
    zero.attributes = 0;
    zero.runCount = 0;
    SearchHit missing{L"folder", LR"(C:\meta\folder)", true};
    DeliverSearchReply({all, SearchState::Ready, {full, zero, missing}, 3});
    TestDirectory listing;
    testHost.Publish(listing);
    listing.data->SetupView(TRUE, &view, nullptr, nullptr);
    const auto& file = listing.files[0];
    const auto& empty = listing.files[1];
    if constexpr (classicHost) {
        Check(CustomMenuOrder(listing.data, 0) == 0 &&
              std::none_of(view.columns.begin(), view.columns.end(), [](const CColumn& column) {
                  return column.ID == COLUMN_ID_CUSTOM && column.SupportSorting;
              }), "classic metadata columns omit unsupported native sort commands");
    } else {
        Check(CustomMenuOrder(listing.data, 4) == leastOpenedSort &&
              CustomMenuOrder(listing.data, 7) == EVERYTHING_SORT_PATH_ASCENDING,
              "Run count and Parent folder have distinct native custom sort commands");
    }
    for (unsigned direction : {0u, 1u}) {
        SearchReply reply{};
        for (unsigned i = 0; i < 40; ++i)
            reply.properties.push_back({L"test", L"Test", firstPropertyOrder + 2 * i});
        const auto selected = reply.properties.back().order;
        reply.key.sort = selected + direction;
        reply.hits = {full, zero};
        for (auto& entry : reply.hits) entry.propertyValues[selected] = L"equal";
        auto page = std::make_shared<ResultPage>(std::move(reply));
        TestDirectory custom;
        Check(ListResultPage(page, &custom, custom.data), "listed a ranked property page");
        TestView properties;
        custom.data->SetupView(TRUE, &properties, nullptr, nullptr);
        auto col = std::find_if(properties.columns.begin(), properties.columns.end(),
            [&](const CColumn& c) { return BaseColumn(c.CustomData) == selected; });
        Check(col != properties.columns.end(), "the selected property remains visible");
        int index = static_cast<int>(col - properties.columns.begin());
        if constexpr (classicHost) {
            Check(!col->SupportSorting && CustomMenuOrder(custom.data, 31) == 0 &&
                  properties.Cell(index, custom.files[0]) == "equal" && properties.Cell(index, custom.files[1]) == "equal" &&
                  std::string_view(custom.files[0].Name) == "001  sample.pdf" && std::string_view(custom.files[1].Name) == "002  empty",
                  "classic Name sorting preserves Everything's order for equal property values");
        } else {
            Check(CustomMenuOrder(custom.data, 31) == selected, "a late property has a native header command");
            col->CustomData |= sortKeyFlag;
            auto firstKey = std::stoul(properties.Cell(index, custom.files[0]));
            auto secondKey = std::stoul(properties.Cell(index, custom.files[1]));
            Check(direction ? firstKey > secondKey : firstKey < secondKey,
                  "native header direction preserves the SDK rank of equal property values");
        }
    }
    listing.data->SetupView(TRUE, &view, nullptr, nullptr);
    Check(view.columns.size() == 12 && (view.columns.back().SupportSorting != FALSE) == !classicHost &&
          view.Cell(11, file) == R"(C:\meta)", "Parent folder is available on request");
    Check(view.columns[1].ID == COLUMN_ID_EXTENSION && view.columns[2].ID == COLUMN_ID_SIZE &&
          view.columns[3].ID == COLUMN_ID_DATE && file.Size.Value == *full.size &&
          file.LastWrite.dwHighDateTime == ft.dwHighDateTime && file.LastWrite.dwLowDateTime == ft.dwLowDateTime &&
          !strcmp(file.Ext, "pdf"), "native sort columns receive full precision values");
    Check(view.Cell(6, file) == "Read-only, Archive, 0x80000000" &&
          view.Cell(7, file) == R"(C:\lists\sample.efu)" && view.Cell(8, file) == "3",
          "optional cells preserve metadata");
    char expected[128]{};
    GetDateFormatA(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &local, nullptr, expected, sizeof(expected));
    Check(view.Cell(4, file) == expected && view.Cell(5, file) == expected,
          "additional file dates can appear together in regional format");

    CQuadWord bytes{};
    SYSTEMTIME dateTime{};
    dateTime.wHour = 23;
    Check(listing.validData == (VALID_DATA_ICONOVERLAY | VALID_DATA_EXTENSION | VALID_DATA_SIZE | VALID_DATA_DATE | VALID_DATA_TIME) &&
          listing.data->GetByteSize(&file, FALSE, &bytes) && bytes.Value == *full.size &&
          listing.data->GetByteSize(&empty, FALSE, &bytes) && bytes.Value == 0 &&
          !listing.data->GetByteSize(&listing.dirs[0], TRUE, &bytes) &&
          listing.data->GetLastWriteDate(&file, FALSE, &dateTime) && dateTime.wYear == 2024 &&
          dateTime.wDay == 5 && dateTime.wHour == 23 &&
          listing.data->GetLastWriteTime(&file, FALSE, &dateTime) && dateTime.wDay == 5 &&
          dateTime.wHour == 12 && dateTime.wMilliseconds == 789 &&
          !listing.data->GetLastWriteDate(&empty, FALSE, &dateTime),
          "SDK byte-size and modification-time callbacks distinguish each row's available values");

    SetVisibleMetadataColumns(ColumnAttributes);
    SearchHit hidden{L"hidden.dat", LR"(C:\meta\hidden.dat)", false};
    hidden.attributes = FILE_ATTRIBUTE_HIDDEN;
    SearchHit system{L"system", LR"(C:\meta\system)", true};
    system.attributes = FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_DIRECTORY;
    DeliverSearchReply({submitted, SearchState::Ready, {hidden, system}, 2});
    TestDirectory attributed;
    testHost.Publish(attributed);
    attributed.data->SetupView(TRUE, &view, nullptr, nullptr);
    Check(attributed.GetFilesCount() == 1 && attributed.GetDirsCount() == 1 &&
          (attributed.validData & VALID_DATA_ATTRIBUTES) == 0 &&
          attributed.files[0].Attr == FILE_ATTRIBUTE_NORMAL && attributed.dirs[0].Attr == FILE_ATTRIBUTE_DIRECTORY &&
          view.Cell(1, attributed.files[0]) == "Hidden" && view.Cell(1, attributed.dirs[0]) == "System, Directory",
          "indexed hidden and system flags remain visible in cells without triggering host row filtering");

    SetVisibleMetadataColumns(0);
    const SearchKey none = submitted;
    DeliverSearchReply({none, SearchState::Ready, {missing}, 1});
    TestDirectory minimal;
    testHost.Publish(minimal);
    minimal.data->SetupView(TRUE, &view, nullptr, nullptr);
    Check(none.metadataColumns == 0 && minimal.validData == (VALID_DATA_EXTENSION | VALID_DATA_ICONOVERLAY) && view.columns.size() == 1 &&
          view.columns.front().ID == COLUMN_ID_NAME, "all optional fields can be hidden");
    provider->CloseFS(fs);
    testHost.listing = nullptr;
    testHost.active = provider->OpenFS("everything", 0);
    if (!testHost.active) throw std::runtime_error("OpenFS failed");
    SetQuery(testHost.active, L"next");
    Check(submitted.instance != none.instance && submitted.metadataColumns == 0,
          "a newly opened search inherits the stored column selection");
    provider->CloseFS(testHost.active);
    testHost.active = nullptr;
    SetVisibleMetadataColumns(defaultMetadataColumns);
}
}

// Exercise the worker independently of Everything: both SDKs publish the same path type.
void CheckAvailabilityTransitions()
{
    wchar_t folder[MAX_PATH], file[MAX_PATH];
    Check(GetTempPathW(MAX_PATH, folder) && GetTempFileNameW(folder, L"evs", 0, file),
          "created an availability fixture");
    auto page = std::make_shared<AvailabilityPage>();
    auto observe = [&](PathState expected) {
        CheckResultPath(page, file);
        const auto deadline = GetTickCount64() + 5000;
        while (!page->changed && GetTickCount64() < deadline) Sleep(5);
        return page->changed.exchange(false) && page->State(file) == expected;
    };
    SetAvailabilityChecksEnabled(false);
    CheckResultPath(page, file);
    Check(page->paths.empty(),
          "disabled availability checks do not enqueue paths");
    SearchReply reply{};
    reply.hits.push_back({L"fixture.txt", file, false});
    auto unchecked = std::make_shared<ResultPage>(std::move(reply));
    TestDirectory listing;
    Check(!unchecked->availability && ListResultPage(unchecked, &listing, listing.data) &&
          listing.files.size() == 1 && listing.files[0].IconOverlayIndex == ICONOVERLAYINDEX_NOTUSED &&
          !listing.data->HasSimplePluginIcon(listing.files[0], FALSE),
          "disabled checks keep native icon loading and omit the availability overlay");
    SetAvailabilityChecksEnabled(true);
    Check(page->State(file) == PathState::Pending, "unprobed paths start pending");
    SearchReply pendingReply{};
    pendingReply.hits.push_back({L"fixture.txt", file, false});
    auto pendingPage = std::make_shared<ResultPage>(std::move(pendingReply), page);
    TestDirectory pendingListing;
    Check(ListResultPage(pendingPage, &pendingListing, pendingListing.data) &&
          pendingListing.files.front().IconOverlayIndex == ICONOVERLAYINDEX_NOTUSED,
          "ordinary FS refresh cannot copy a stale pending overlay");
    TestView iconView;
    pendingListing.data->SetupView(TRUE, &iconView, nullptr, nullptr);
    Check(iconView.PaintIcon(pendingListing.files.front()) == 4,
          "the first paint queues the path and selects its pending placeholder");
    bool present = observe(PathState::Present);
    Check(iconView.PaintIcon(pendingListing.files.front()) == 0,
          "the same row loses its pending badge when the worker finds the file");
    bool removed = DeleteFileW(file) != FALSE;
    CheckResultPath(page, file);
    StopAvailabilityChecks();
    Check(page->State(file) == PathState::Present && !page->changed,
          "the same query retains its first availability result");
    page = std::make_shared<AvailabilityPage>();
    bool missing = removed && observe(PathState::Missing);
    SearchReply missingReply{};
    missingReply.hits.push_back({L"fixture.txt", file, false});
    auto missingPage = std::make_shared<ResultPage>(std::move(missingReply), page);
    TestDirectory missingListing;
    Check(ListResultPage(missingPage, &missingListing, missingListing.data) &&
          iconView.PaintIcon(missingListing.files.front()) == 2,
          "the missing file uses the crossed placeholder");
    hideUnavailableResults = true;
    SearchReply mixed{};
    mixed.total = 4;
    mixed.hits = {{L"same", L"C:\\online\\same", false}, {L"same", file, false},
                  {L"folder", L"C:\\offline\\folder", true}, {L"denied", L"C:\\denied", true}};
    page->paths[mixed.hits[0].path] = PathState::Present;
    page->paths[mixed.hits[2].path] = PathState::Missing;
    page->paths[mixed.hits[3].path] = PathState::Unknown;
    auto mixedPage = std::make_shared<ResultPage>(std::move(mixed), page);
    TestDirectory hidden;
    Check(ListResultPage(mixedPage, &hidden, hidden.data) && hidden.files.size() == 1 &&
          hidden.dirs.size() == 1 && FindResultHit(mixedPage.get(), &hidden.files[0])->path == L"C:\\online\\same" &&
          FindResultHit(mixedPage.get(), &hidden.dirs[0])->path == L"C:\\denied",
          "hide only confirmed missing files and folders by full path");
    hideUnavailableResults = false;
    TestDirectory shown;
    Check(ListResultPage(mixedPage, &shown, shown.data) && shown.files.size() == 2 && shown.dirs.size() == 2,
          "clearing the hide setting restores the same page");
    HANDLE restored = CreateFileW(file, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    bool presentAgain = false;
    if (restored != INVALID_HANDLE_VALUE) {
        CloseHandle(restored);
        page = std::make_shared<AvailabilityPage>();
        presentAgain = observe(PathState::Present);
        DeleteFileW(file);
    }
    StopAvailabilityChecks();
    Check(present && missing && presentAgain,
          "new searches detect disappearance and recovery of the same file");
}

int main()
{
    try {
        Check(shortenResultLabels && AvailabilityChecksEnabled() && !hideUnavailableResults,
              "fresh preferences shorten labels and mark unavailable items while keeping them visible");
        const std::wstring boundary = std::wstring(18, L'a') + L"\U0001F680" + std::wstring(30, L'b') + L".pdf";
        const std::wstring folder = LR"(C:\projects\)" + std::wstring(75, L'x') + LR"(\latest)";
        SearchReply compactReply{};
        compactReply.key.sort = EVERYTHING_SORT_NAME_ASCENDING;
        compactReply.hits.push_back({boundary, folder + L"\\" + boundary, false});
        auto compactPage = std::make_shared<ResultPage>(std::move(compactReply));
        const auto& row = compactPage->rows.front();
        Check(row.displayParent == DisplayText(folder, 1023) && row.hit.path == folder + L"\\" + boundary,
              "the original parent and filename survive layout changes");
        TestDirectory masked;
        Check(ListResultPage(compactPage, &masked, masked.data, true) &&
              masked.files.front().Name == DisplayText(boundary, MAX_PATH - 5), "panel masks receive the full filename");
        layoutWindow = CreateWindowW(L"STATIC", nullptr, WS_POPUP, 0, 0, 320, 20, nullptr, nullptr, nullptr, nullptr);
        Check(layoutWindow != nullptr, "created a measurable viewport");
        SetVisibleMetadataColumns(ColumnParent);
        TestView narrow;
        narrow.listing = masked.data;
        masked.data->SetupView(TRUE, &narrow, nullptr, nullptr);
        auto folderCell = narrow.Cell(1, masked.files.front());
        Check(folderCell.size() < row.displayParent.size() && folderCell.substr(folderCell.size()-6) == "latest",
              "a narrow Parent folder cell retains the final folder");
        if constexpr (classicHost) {
            const auto& name = narrow.columns.front();
            const auto& file = masked.files.front();
            const auto& layout = static_cast<ListingData*>(masked.data)->layout;
            Check(name.FixedWidth && name.Width > 0 && static_cast<int>(name.Width) < TextWidth(layout.dc, row.displayName),
                  "a narrow classic Detailed Name cell is fixed below the width of the complete filename");
            Check(name.ID == COLUMN_ID_NAME && name.SupportSorting && !name.GetText && narrow.columns.size() == 2 &&
                  std::string_view(file.Name) == row.displayName && std::string_view(file.Ext) == "pdf",
                  "classic Name retains native rendering, sorting and the full basename with Ext hidden");

            SetVisibleMetadataColumns(ColumnParent | ColumnExtension);
            TestView withExtension;
            masked.data->SetupView(TRUE, &withExtension, nullptr, nullptr);
            Check(withExtension.columns.at(1).ID == COLUMN_ID_EXTENSION && withExtension.columns[0].FixedWidth &&
                  std::string_view(file.Name) == row.displayName && std::string_view(file.Ext) == "pdf",
                  "the optional native Ext column receives the original extension while Name is constrained");
            SetVisibleMetadataColumns(ColumnParent);
        } else {
            const auto& layout = static_cast<ListingData*>(masked.data)->layout;
            Check(static_cast<int>(narrow.columns[0].Width) + layout.parent + MulDiv(10, layout.dpi, 96) <=
                      layout.viewport - MulDiv(12, layout.dpi, 96),
                  "automatic Name and Parent folder widths leave a scaled margin at the panel edge");
            auto nameCell = narrow.Cell(0, masked.files.front());
            Check(nameCell.size() < strlen(masked.files.front().Name) && nameCell.substr(nameCell.size()-4) == ".pdf",
                  "a narrow Name cell retains the extension");
        }
        SetWindowPos(layoutWindow, nullptr, 0, 0, 1800, 20, SWP_NOACTIVATE | SWP_NOZORDER);
        Check(ResultLayoutResized(masked.data), "resizing schedules a new layout");
        TestView compactView;
        compactView.listing = masked.data;
        masked.data->SetupView(TRUE, &compactView, nullptr, nullptr);
        Check(compactView.Cell(1, masked.files.front()) == row.displayParent, "a wide cell shows the complete parent path");
        if constexpr (classicHost) {
            const auto& wideName = compactView.columns.front();
            Check(!wideName.FixedWidth && wideName.Width == 0 && wideName.ID == COLUMN_ID_NAME &&
                  std::string_view(masked.files.front().Name) == row.displayName,
                  "widening the classic Detailed panel restores automatic Name sizing for the complete filename");

            SetWindowPos(layoutWindow, nullptr, 0, 0, 320, 20, SWP_NOACTIVATE | SWP_NOZORDER);
            TestView fixed;
            fixed.columns.front().Width = 113;
            fixed.columns.front().FixedWidth = TRUE;
            masked.data->SetupView(TRUE, &fixed, nullptr, nullptr);
            Check(fixed.columns.front().FixedWidth && fixed.columns.front().Width == 113,
                  "the classic layout respects an existing fixed Name width");

            for (DWORD mode : {VIEW_MODE_BRIEF, VIEW_MODE_ICONS, VIEW_MODE_THUMBNAILS, VIEW_MODE_TILES}) {
                TestView other(mode);
                other.columns.front().Width = 113;
                masked.data->SetupView(TRUE, &other, nullptr, nullptr);
                const auto& name = other.columns.front();
                Check(name.ID == COLUMN_ID_NAME && !name.GetText && !name.FixedWidth && name.Width == 113,
                      "a non-Detailed classic view retains the host's native Name and width");
            }

            shortenResultLabels = false;
            TestView automatic;
            automatic.columns.front().Width = 113;
            masked.data->SetupView(TRUE, &automatic, nullptr, nullptr);
            const auto& automaticName = automatic.columns.front();
            Check(automaticName.ID == COLUMN_ID_NAME && !automaticName.GetText &&
                  !automaticName.FixedWidth && automaticName.Width == 113,
                  "disabling shortening preserves the native Detailed Name and its automatic width policy");
        } else {
            Check(compactView.Cell(0, masked.files.front()) == masked.files.front().Name, "a wide cell shows the complete name");
            compactView.columns[0].CustomData |= sortKeyFlag;
            Check(compactView.Cell(0, masked.files.front()) == DisplayText(boundary, 255), "Name header sorts on the full text");
        }
        DestroyWindow(layoutWindow);
        layoutWindow = nullptr;
        SetVisibleMetadataColumns(defaultMetadataColumns);
        shortenResultLabels = false;
        CheckChangeDriveItem();
        RunChecks();
        CheckMetadata();
        CheckAvailabilityTransitions();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
