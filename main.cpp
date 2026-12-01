\
    #include <Geode/Geode.hpp>
    #include <Geode/modify/PlayLayer.hpp>
    #include <Geode/ui/TextInput.hpp>
    #include <Geode/binding/ButtonSprite.hpp>

    using namespace geode::prelude;

    struct Note {
        std::string title;
        std::string body;
    };

    template <>
    struct matjson::Serialize<Note> {
        static Result<Note> fromJson(matjson::Value const& value) {
            GEODE_UNWRAP_INTO(std::string title, value["title"].asString());
            GEODE_UNWRAP_INTO(std::string body, value["body"].asString());
            return Ok(Note{ title, body });
        }

        static matjson::Value toJson(Note const& note) {
            auto value = matjson::Value();
            value["title"] = note.title;
            value["body"] = note.body;
            return value;
        }
    };

    namespace {
        std::vector<Note> loadNotes() {
            return Mod::get()->getSavedValue<std::vector<Note>>("notes", {});
        }

        void storeNotes(std::vector<Note> const& notes) {
            Mod::get()->setSavedValue("notes", notes);
        }
    }

    class NotesPanel final : public CCLayer {
    protected:
        std::vector<Note> m_notes;
        size_t m_selected = 0;
        TextInput* m_titleInput = nullptr;
        TextInput* m_bodyInput = nullptr;
        CCLabelBMFont* m_counter = nullptr;

        bool init() {
            if (!CCLayer::init()) return false;

            m_notes = loadNotes();
            m_selected = m_notes.empty() ? 0 : m_notes.size() - 1;

            auto win = CCDirector::sharedDirector()->getWinSize();

            // Dimmed full-screen backdrop.
            auto shade = CCLayerColor::create({ 7, 5, 13, 190 }, win.width, win.height);
            shade->setPosition({ 0, 0 });
            this->addChild(shade, 0);

            // Main rounded-looking panel built from a dark card and purple header.
            constexpr float panelW = 360.f;
            constexpr float panelH = 245.f;
            auto panel = CCLayerColor::create({ 24, 19, 34, 255 }, panelW, panelH);
            panel->setPosition({ (win.width - panelW) / 2.f, (win.height - panelH) / 2.f });
            this->addChild(panel, 1);

            auto header = CCLayerColor::create({ 104, 62, 158, 255 }, panelW, 38.f);
            header->setPosition({ 0, panelH - 38.f });
            panel->addChild(header);

            auto heading = CCLabelBMFont::create("NOTES", "bigFont.fnt");
            heading->setAnchorPoint({ 0.f, 0.5f });
            heading->setScale(0.55f);
            heading->setPosition({ 16.f, panelH - 19.f });
            panel->addChild(heading, 2);

            auto subtitle = CCLabelBMFont::create("Your level-side notebook", "chatFont.fnt");
            subtitle->setAnchorPoint({ 0.f, 0.5f });
            subtitle->setScale(0.48f);
            subtitle->setColor({ 190, 177, 207 });
            subtitle->setPosition({ 16.f, panelH - 54.f });
            panel->addChild(subtitle);

            m_titleInput = TextInput::create(panelW - 32.f, "Note title", "bigFont.fnt");
            m_titleInput->setPosition({ panelW / 2.f, panelH - 91.f });
            m_titleInput->setScale(0.72f);
            panel->addChild(m_titleInput);

            m_bodyInput = TextInput::create(panelW - 32.f, "Write your note here...", "chatFont.fnt");
            m_bodyInput->setPosition({ panelW / 2.f, panelH - 133.f });
            m_bodyInput->setScale(0.72f);
            panel->addChild(m_bodyInput);

            m_counter = CCLabelBMFont::create("", "chatFont.fnt");
            m_counter->setScale(0.45f);
            m_counter->setColor({ 177, 157, 201 });
            m_counter->setPosition({ panelW / 2.f, 77.f });
            panel->addChild(m_counter);

            auto menu = CCMenu::create();
            menu->setPosition({ 0, 0 });
            panel->addChild(menu, 3);

            auto addButton = [&](char const* text, CCPoint pos, SEL_MenuHandler callback, char const* texture) {
                auto sprite = ButtonSprite::create(text, "bigFont.fnt", texture, 0.65f);
                auto item = CCMenuItemSpriteExtra::create(sprite, this, callback);
                item->setPosition(pos);
                menu->addChild(item);
            };

            addButton("NEW", { 56.f, 43.f }, menu_selector(NotesPanel::onNew), "GJ_button_04.png");
            addButton("SAVE", { 142.f, 43.f }, menu_selector(NotesPanel::onSave), "GJ_button_01.png");
            addButton("DELETE", { 238.f, 43.f }, menu_selector(NotesPanel::onDelete), "GJ_button_06.png");
            addButton("CLOSE", { 320.f, 43.f }, menu_selector(NotesPanel::onClose), "GJ_button_05.png");

            auto prevSprite = ButtonSprite::create("<", "bigFont.fnt", "GJ_button_04.png", 0.55f);
            auto prev = CCMenuItemSpriteExtra::create(prevSprite, this, menu_selector(NotesPanel::onPrev));
            prev->setPosition({ 115.f, 77.f });
            menu->addChild(prev);

            auto nextSprite = ButtonSprite::create(">", "bigFont.fnt", "GJ_button_04.png", 0.55f);
            auto next = CCMenuItemSpriteExtra::create(nextSprite, this, menu_selector(NotesPanel::onNext));
            next->setPosition({ 245.f, 77.f });
            menu->addChild(next);

            refreshEditor();
            return true;
        }

        void refreshEditor() {
            if (m_notes.empty() || m_selected >= m_notes.size()) {
                m_titleInput->setString("", false);
                m_bodyInput->setString("", false);
                m_counter->setString("No saved notes  |  Create one with NEW");
                return;
            }

            auto const& note = m_notes[m_selected];
            m_titleInput->setString(note.title, false);
            m_bodyInput->setString(note.body, false);
            m_counter->setString(fmt::format("Note {} of {}", m_selected + 1, m_notes.size()).c_str());
        }

        void onNew(CCObject*) {
            m_notes.push_back({ "", "" });
            m_selected = m_notes.size() - 1;
            refreshEditor();
            m_titleInput->focus();
        }

        void onSave(CCObject*) {
            auto title = m_titleInput->getString();
            auto body = m_bodyInput->getString();

            if (title.empty()) {
                Notification::create("Add a title first", NotificationIcon::Warning)->show();
                return;
            }

            if (m_notes.empty()) m_notes.push_back({ title, body });
            else m_notes[m_selected] = { title, body };

            storeNotes(m_notes);
            refreshEditor();
            Notification::create("Note saved", NotificationIcon::Success)->show();
        }

        void onDelete(CCObject*) {
            if (m_notes.empty() || m_selected >= m_notes.size()) return;
            m_notes.erase(m_notes.begin() + static_cast<long>(m_selected));
            if (!m_notes.empty() && m_selected >= m_notes.size()) m_selected = m_notes.size() - 1;
            storeNotes(m_notes);
            refreshEditor();
            Notification::create("Note deleted", NotificationIcon::Info)->show();
        }

        void onPrev(CCObject*) {
            if (m_notes.empty()) return;
            m_selected = m_selected == 0 ? m_notes.size() - 1 : m_selected - 1;
            refreshEditor();
        }

        void onNext(CCObject*) {
            if (m_notes.empty()) return;
            m_selected = (m_selected + 1) % m_notes.size();
            refreshEditor();
        }

        void onClose(CCObject*) {
            this->removeFromParentAndCleanup(true);
        }

    public:
        static NotesPanel* create() {
            auto ret = new NotesPanel();
            if (ret->init()) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }
    };

    class $modify(NeonNotesPlayLayer, PlayLayer) {
bool init(GJGameLevel* level, bool dontCreateObjects) {
    if (!PlayLayer::init(level, dontCreateObjects)) return false;
if (!PlayLayer::init(level, dontCreateObjects)) return false;

            auto win = CCDirector::sharedDirector()->getWinSize();
            auto menu = CCMenu::create();
            menu->setPosition({ 0, 0 });

            auto sprite = ButtonSprite::create("NOTES", "bigFont.fnt", "GJ_button_04.png", 0.65f);
            auto button = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(NeonNotesPlayLayer::onOpenNotes)
            );
            button->setPosition({ win.width - 43.f, win.height - 28.f });
            menu->addChild(button);
            this->addChild(menu, 1000);

            return true;
        }

        void onOpenNotes(CCObject*) {
            if (auto panel = NotesPanel::create()) {
                this->addChild(panel, 10000);
            }
        }
    };
