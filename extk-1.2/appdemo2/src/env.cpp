//
// Copyright (C) 2025 C.H Park <execunix@gmail.com>
// SPDX-License-Identifier:     GPL-2.0+
//

#include "osal/osal.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <charconv>
#include <cstring>
#include <exdebug.h>
#include <exthread.h>
#include <extools.h>
#include <fstream>
#include <string>
#include <utility>
#include <locale.h>
#ifdef __linux__
#include <sys/file.h>
#endif
#include "env.h"

namespace demo2 {

Env env;

// A key=value pair of the ini file. The table drives both load and save, so a
// new entry needs no change in the parser.
struct EnvItem {
    const char* key;
    int32*      ref;
};

static EnvItem env_items[] = {
    { "wnd.show",   &env.wnd.show },
    { "wnd.x",      &env.wnd.x },
    { "wnd.y",      &env.wnd.y },
    { "wnd.w",      &env.wnd.w },
    { "wnd.h",      &env.wnd.h },
    { "fb0_rotate", &env.fb0_rotate },
    { "tch_rotate", &env.tch_rotate },
    { "tch_flip_h", &env.tch_flip_h },
    { "tch_flip_v", &env.tch_flip_v },
    { "dp_evt",     &env.dp_evt },
    { "dp_fps",     &env.dp_fps },
    { "dp_msg",     &env.dp_msg },
    { "dp_cbtrk",   &env.dp_cbtrk },
};

static constexpr size_t env_item_count = sizeof(env_items) / sizeof(env_items[0]);

/** @brief 장치 상태와 분리한 INI 설정의 스냅샷. */
struct EnvFileData {
    std::array<int32, env_item_count> values{};
    std::string locale;
    UiSettings ui;
    UserProfiles users;
};

static EnvFileData default_config;
static EnvFileData saved_local;

/**
 * @brief 메모리에 있는 설정 파일 항목을 복사한다.
 * @return 현재 정수 설정, 로캘, UI 설정과 사용자 목록의 스냅샷.
 */
static EnvFileData currentConfig()
{
    EnvFileData current;
    for (size_t i = 0; i < env_item_count; ++i) {
        current.values[i] = *env_items[i].ref;
    }
    current.locale = env.locale;
    current.ui = env.ui;
    current.users = env.users;
    return current;
}

/**
 * @brief 저장된 값과 비교할 현재 인스턴스의 기준을 기록한다.
 * @details 장치의 초기 크기와 입력 설정을 적용한 뒤 호출하면 실행 중에
 * 바뀐 값만 이후 저장에 반영할 수 있다.
 */
void beginEnvSession()
{
    saved_local = currentConfig();
}

/**
 * @brief 프로세스의 전체 로캘을 설정한다.
 * @details 로캘을 적용할 수 없으면 진단 로그를 남기고 기존 로캘에서 계속 실행한다.
 * @param[in] env_locale `setlocale()`에 전달할 로캘 이름.
 */
static void set_env_locale(const char* const env_locale)
{
    if (setlocale(LC_ALL, env_locale) == nullptr) {
        dprint("setlocale(%s) failed.\n", env_locale);
    }
}

// Trim the leading and the trailing white characters and the quotes.
/**
 * @brief INI 키 또는 값의 양 끝 공백과 따옴표를 제거한다.
 * @details 문자열 내부에 포함된 공백과 따옴표는 유지한다.
 * @param[in] src 정리할 문자열.
 * @return 양 끝을 정리한 문자열. 남는 문자가 없으면 빈 문자열.
 */
static std::string trim(const std::string& src)
{
    static const char* const tch = " \t\r\n'\"";
    const size_t head = src.find_first_not_of(tch);
    if (head == std::string::npos) {
        return std::string();
    }
    const size_t tail = src.find_last_not_of(tch);
    return src.substr(head, (tail - head) + 1UL);
}

/**
 * @brief 표시 이름에 입력할 수 있는 유니코드 문자인지 확인한다.
 * @details 출력 가능한 ASCII와 한글 자모, 호환 자모 및 완성형 한글을 허용한다.
 * @param[in] ch 검사할 유니코드 코드 포인트.
 * @return 허용 범위에 속하면 true.
 */
bool isUserNameCharacter(const char32_t ch)
{
    return ((ch >= U' ') && (ch <= U'~')) ||
           ((ch >= 0x1100) && (ch <= 0x11FF)) ||
           ((ch >= 0x3131) && (ch <= 0x318E)) ||
           ((ch >= 0xAC00) && (ch <= 0xD7A3));
}

/**
 * @brief UTF-8 표시 이름을 검증해 편집에 사용하는 UTF-32 문자열로 변환한다.
 * @details 지원하는 1바이트와 3바이트 문자를 읽으며 연속 바이트, 과잉 인코딩,
 * 허용 문자 범위, 최대 32자 제한을 확인한다.
 * @param[in] text 검증할 UTF-8 이름.
 * @return 변환한 이름. 입력이 비었거나 유효하지 않으면 빈 문자열.
 */
std::u32string userNameFromUtf8(const std::string_view text)
{
    std::u32string name;
    for (size_t i = 0; i < text.size(); ++i) {
        const auto first = static_cast<unsigned char>(text[i]);
        char32_t ch = first;
        if (first >= 0x80) {
            // ASCII and Hangul are the only supported characters in this field.
            if ((first < 0xE0) || (first > 0xEF) || (text.size() - i < 3)) {
                return {};
            }
            const auto second = static_cast<unsigned char>(text[++i]);
            const auto third = static_cast<unsigned char>(text[++i]);
            if (((second & 0xC0) != 0x80) || ((third & 0xC0) != 0x80)) {
                return {};
            }
            ch = ((first & 0x0F) << 12) | ((second & 0x3F) << 6) | (third & 0x3F);
            if (ch < 0x800) {
                return {};
            }
        }
        if (!isUserNameCharacter(ch) || (name.size() == UserProfile::name_length)) {
            return {};
        }
        name.push_back(ch);
    }
    return name;
}

/**
 * @brief 편집 중인 UTF-32 표시 이름을 UTF-8로 인코딩한다.
 * @details ASCII는 1바이트, 지원하는 한글은 3바이트로 인코딩한다.
 * @param[in] text 표시 이름에 허용되는 문자로 구성된 문자열.
 * @return 저장과 그리기에 사용할 UTF-8 바이트 문자열.
 */
std::string userNameToUtf8(const std::u32string_view text)
{
    std::string bytes;
    for (const char32_t ch : text) {
        if (ch <= 0x7F) {
            bytes.push_back(static_cast<char>(ch));
        } else {
            bytes.push_back(static_cast<char>(0xE0 | (ch >> 12)));
            bytes.push_back(static_cast<char>(0x80 | ((ch >> 6) & 0x3F)));
            bytes.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
        }
    }
    return bytes;
}

/**
 * @brief INI에서 읽은 표시 이름을 검증하고 프로필에 반영한다.
 * @details 양 끝의 공백, 탭, 캐리지 리턴을 제거하고 문자 범위와 버퍼 용량을
 * 확인한다. 유효한 이름은 널 종료 문자와 함께 저장한다.
 * @param[in,out] profile 이름을 저장할 프로필. 검증이 실패하면 기존 값 유지.
 * @param[in] value INI의 원래 값.
 * @return 프로필에 이름을 저장했으면 true.
 */
static bool load_user_name(UserProfile& profile, const std::string_view value)
{
    const size_t first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) {
        return false;
    }
    const auto name = value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
    if ((name.size() >= UserProfile::name_capacity) || userNameFromUtf8(name).empty()) {
        return false;
    }
    std::copy(name.begin(), name.end(), profile.name);
    profile.name[name.size()] = '\0';
    return true;
}

/**
 * @brief INI의 역할 문자열을 사용자 역할 열거값으로 변환한다.
 * @details `operator`와 `observer`에 해당할 때만 기존 역할을 변경한다.
 * @param[in,out] profile 역할을 반영할 프로필.
 * @param[in] value 양 끝을 정리한 INI 값.
 */
static void load_user_role(UserProfile& profile, const std::string_view value)
{
    if (value == "operator") {
        profile.role = UserProfile::Role::Operator;
    } else if (value == "observer") {
        profile.role = UserProfile::Role::Observer;
    }
}

/**
 * @brief INI의 사용자 인덱스 또는 사용자 수를 정수로 읽는다.
 * @details `from_chars()`가 숫자 범위 안에서 입력 전체를 읽었는지 확인한다.
 * @param[in] text 변환할 십진수 문자열.
 * @param[out] number 변환 결과. 호출자는 반환값이 true일 때 사용한다.
 * @return 변환에 성공하고 입력 끝까지 읽었으면 true.
 */
static bool parse_user_number(const std::string_view text, size_t& number)
{
    const char* const end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    return (result.ec == std::errc{}) && (result.ptr == end);
}

/**
 * @brief 환경에 기본값을 채우고 실행 디렉터리의 설정을 불러온다.
 * @details 창, 장치, 로그, UI 및 사용자 목록을 초기화한 뒤 INI를 읽고
 * 프로세스 로캘을 적용한다. 파일이 없으면 기본값으로 실행을 계속할 수 있다.
 * @return 환경 초기화 완료를 뜻하는 true.
 */
bool initEnv() noexcept
{
    #ifdef __linux__
    if (getcwd(&env.cwd[0], sizeof(env.cwd)) == nullptr) {
        env.cwd[0] = '.';
        env.cwd[1] = '\0';
    }
    #else // __linux__
    (void)snprintf(&env.cwd[0], sizeof(env.cwd), "%s", exModulePath);
    #endif // __linux__
    dprint("cwd: %s\n", &env.cwd[0]);

    // tbd - install "ko_KR.UTF-8" on the target to show the korean strings.
    (void)snprintf(&env.locale[0], sizeof(env.locale), "%s", "en_US.UTF-8");

    env.sm_w = 800;
    env.sm_h = 480;

    env.fb0_w = 0;
    env.fb0_h = 0;
    env.fb0_bpp = 0;
    env.fb0_bpl = 0;
    env.fb0_rotate = 0;
    env.fb0_bits = nullptr;

    env.abs_x_min = 0;
    env.abs_x_max = 799;
    env.abs_y_min = 0;
    env.abs_y_max = 479;
    env.tch_flip_h = 0;
    env.tch_flip_v = 0;
    env.tch_rotate = 0;

    env.gui_tick = 0UL;
    env.flush_count = 0UL;

    env.wnd.show = 1;
    env.wnd.x = 0;
    env.wnd.y = 0;
    env.wnd.w = 800;
    env.wnd.h = 480;

    env.dp_evt = 9; // quiet, see the comment in env.h
    env.dp_fps = 9;
    env.dp_msg = 9;
    env.dp_cbtrk = 9;
    env.ui = UiSettings{};
    env.users = { UserProfile{} };

    default_config = currentConfig();
    (void)loadEnv();
    beginEnvSession();

    set_env_locale(&env.locale[0]);

    return true;
}

/**
 * @brief INI의 창, UI, 로그 및 사용자 설정을 스냅샷으로 읽는다.
 * @details 새 목록은 인덱스 순서로 최대 100명까지 읽고 유효한 이름만 포함한다.
 * 목록 정보가 없는 이전 형식에서는 단일 사용자 설정을 사용한다.
 * 파일에 없는 정수와 UI 항목은 호출자가 지정한 값을 유지한다.
 * @param[in,out] fp 열어 둔 INI 입력 스트림.
 * @param[in,out] config 읽은 설정을 적용할 스냅샷.
 * @return 끝까지 읽었으면 true.
 */
static bool readEnv(std::istream& fp, EnvFileData& config)
{
    struct UserEntry {
        UserProfile profile;
        bool has_name = false;
    };
    std::array<UserEntry, max_user_profiles> user_entries;
    UserProfile legacy_user;
    size_t users_count = max_user_profiles;
    bool has_users_count = false;

    // std::getline reads a line of any length and keeps the last line even
    // when the file does not end with a new line character.
    std::string line;
    while (std::getline(fp, line)) {
        const size_t del = line.find('=');
        if (del == std::string::npos) {
            continue; // not a key=value line, a comment for example
        }
        const std::string key = trim(line.substr(0UL, del));
        const std::string_view raw_value = std::string_view(line).substr(del + 1);
        if (key == "user.name") {
            (void)load_user_name(legacy_user, raw_value);
            continue;
        }
        const std::string val = trim(line.substr(del + 1UL));
        if (key == "user.role") {
            load_user_role(legacy_user, val);
            continue;
        }
        if (key == "users.count") {
            size_t count = 0;
            if (parse_user_number(val, count)) {
                users_count = std::min(count, max_user_profiles);
                has_users_count = true;
            }
            continue;
        }
        if (key.compare(0, 6, "users.") == 0) {
            const size_t dot = key.find('.', 6);
            size_t index = 0;
            if ((dot != std::string::npos) &&
                parse_user_number(std::string_view(key).substr(6, dot - 6), index) &&
                (index < max_user_profiles)) {
                UserEntry& entry = user_entries[index];
                const auto field = std::string_view(key).substr(dot + 1);
                if (field == "name") {
                    if (load_user_name(entry.profile, raw_value)) {
                        entry.has_name = true;
                    }
                } else if (field == "role") {
                    load_user_role(entry.profile, val);
                }
            }
            continue;
        }
        if (key.empty() || val.empty()) {
            continue;
        }
        if (key == "locale") {
            config.locale = val.substr(0, sizeof(env.locale) - 1);
            continue;
        }
        if (key == "ui.theme") {
            if (val == "day") {
                config.ui.theme = UiTheme::Day;
            } else if (val == "night") {
                config.ui.theme = UiTheme::Night;
            }
            continue;
        }
        if (key == "ui.language") {
            if (val == "en") {
                config.ui.language = UiLanguage::English;
            } else if (val == "ko") {
                config.ui.language = UiLanguage::Korean;
            }
            continue;
        }
        for (size_t i = 0UL; i < env_item_count; ++i) {
            if (key == env_items[i].key) {
                config.values[i] = atoi32(val.c_str());
                break;
            }
        }
    }
    if (!fp.eof() || fp.bad()) {
        return false;
    }

    UserProfiles users;
    for (size_t i = 0; i < users_count; ++i) {
        if (user_entries[i].has_name) {
            users.push_back(user_entries[i].profile);
        }
    }
    if (!has_users_count && users.empty()) {
        users.push_back(legacy_user);
    }
    config.users = std::move(users);
    return true;
}

/**
 * @brief 임시 파일을 대상 경로로 옮겨 기존 파일을 대체한다.
 * @details POSIX의 `rename()`은 대상을 덮어쓰지만 Windows의 CRT는 대상이 이미
 * 있으면 실패하므로 교체를 허용하는 Win32 호출을 사용한다.
 * @param[in] tmpfile 옮길 임시 파일 경로.
 * @param[in] envfile 대체할 대상 파일 경로.
 * @return 교체에 성공했으면 true.
 */
static bool replaceFile(const char* const tmpfile, const char* const envfile)
{
#ifdef WIN32
    if (MoveFileExA(tmpfile, envfile, MOVEFILE_REPLACE_EXISTING) != 0) {
        return true;
    }
    const DWORD error = GetLastError();
    dprint1(0, "replace(%s) failed (Win32 error %lu)\n", envfile, error);
#else
    if (rename(tmpfile, envfile) == 0) {
        return true;
    }
    dprint1(0, "replace(%s) failed: %s\n", envfile, exstrerr());
#endif
    return false;
}

/**
 * @brief 병합한 설정과 사용자 목록을 INI에 기록한다.
 * @details 프로세스별 임시 파일에 작성하고 닫은 뒤 대상 파일을 교체한다.
 * 쓰기 또는 이름 변경에 실패하면 임시 파일을 정리한다.
 * @param[in] envfile 저장할 INI 파일 경로.
 * @param[in] config 기록할 설정의 스냅샷.
 * @return 대상 파일 교체에 성공했으면 true.
 */
static bool writeEnv(const char* const envfile, const EnvFileData& config)
{
    // Keep simultaneous instances from writing to the same temporary file.
#ifdef WIN32
    const auto process_id = GetCurrentProcessId();
#else
    const auto process_id = getpid();
#endif
    const std::string tmpfile = std::string(envfile) + "." + std::to_string(process_id) + ".tmp";

    std::ofstream fp(tmpfile, std::ofstream::trunc);
    if (!fp.is_open()) {
        dprint("ofstream(%s) fail. %s\n", tmpfile.c_str(), exstrerr());
        return false;
    }
    fp << "locale=" << config.locale << "\n";
    fp << "ui.theme=" << (config.ui.theme == UiTheme::Day ? "day" : "night") << "\n";
    fp << "ui.language=" << (config.ui.language == UiLanguage::Korean ? "ko" : "en") << "\n";
    fp << "users.count=" << config.users.size() << "\n";
    for (size_t i = 0; i < config.users.size(); ++i) {
        const UserProfile& user = config.users[i];
        fp << "users." << i << ".name=" << user.name << "\n";
        fp << "users." << i << ".role=" << (user.role == UserProfile::Role::Operator ? "operator" : "observer") << "\n";
    }
    for (size_t i = 0UL; i < env_item_count; ++i) {
        fp << env_items[i].key << "=" << config.values[i] << "\n";
    }
    (void)fp.flush();
    fp.close();

    if (!fp) {
        dprint("write(%s) fail. %s\n", tmpfile.c_str(), exstrerr());
        (void)remove(tmpfile.c_str());
        return false;
    }
    if (!replaceFile(tmpfile.c_str(), envfile)) {
        (void)remove(tmpfile.c_str());
        return false;
    }
    return true;
}

/**
 * @brief 사용자 목록의 순서와 각 이름 및 역할이 같은지 확인한다.
 * @param[in] left 비교할 첫 목록.
 * @param[in] right 비교할 둘째 목록.
 * @return 모든 항목이 같은 순서로 일치하면 true.
 */
static bool sameProfiles(const UserProfiles& left, const UserProfiles& right)
{
    return std::equal(left.begin(), left.end(), right.begin(), right.end(),
                      [](const UserProfile& a, const UserProfile& b) {
                          return a.role == b.role && std::strcmp(a.name, b.name) == 0;
                      });
}

/** @brief INI를 다시 읽고 교체하는 동안 인스턴스 사이에 유지하는 배타적 잠금. */
class EnvFileLock {
#ifdef WIN32
    HANDLE file = INVALID_HANDLE_VALUE;
#else
    int file = -1;
#endif

public:
    /**
     * @brief INI 경로에 대응하는 잠금 파일을 열고 배타적으로 잠근다.
     * @param[in] path 잠금 파일 경로.
     */
    explicit EnvFileLock(const char* path)
    {
#ifdef WIN32
        file = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        OVERLAPPED region{};
        if (file != INVALID_HANDLE_VALUE &&
            !LockFileEx(file, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &region)) {
            (void)CloseHandle(file);
            file = INVALID_HANDLE_VALUE;
        }
#else
        file = open(path, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
        if (file >= 0) {
            int result;
            do {
                result = flock(file, LOCK_EX);
            } while (result != 0 && errno == EINTR);
            if (result != 0) {
                (void)close(file);
                file = -1;
            }
        }
#endif
    }

    /** @brief 잠금 파일을 닫아 잠금을 해제한다. */
    ~EnvFileLock()
    {
#ifdef WIN32
        if (file != INVALID_HANDLE_VALUE) {
            (void)CloseHandle(file);
        }
#else
        if (file >= 0) {
            (void)close(file);
        }
#endif
    }

    /** @brief 잠금을 정상적으로 얻었으면 true를 반환한다. */
    explicit operator bool() const
    {
#ifdef WIN32
        return file != INVALID_HANDLE_VALUE;
#else
        return file >= 0;
#endif
    }

    EnvFileLock(const EnvFileLock&) = delete;
    EnvFileLock& operator=(const EnvFileLock&) = delete;
};

/**
 * @brief INI를 읽고 앱 환경에 반영한다.
 * @details 파일을 끝까지 읽은 뒤 창 크기를 최소 640×360으로 보정한다.
 * @param[in] envfile 읽을 INI 파일 경로.
 * @return 환경을 불러왔으면 true.
 */
bool loadEnv(const char* const envfile) noexcept
{
#ifdef WIN32
    // An open CRT stream can block MoveFileEx, so coordinate readers and
    // writers with the same lock. Read-only installations can still load.
    const std::string lock_path = std::string(envfile) + ".lock";
    const EnvFileLock lock(lock_path.c_str());
    if (!lock) {
        dprint("loadEnv: cannot lock %s\n", lock_path.c_str());
    }
#endif
    std::ifstream fp(envfile);
    if (!fp.is_open()) {
        dprint("ifstream(%s) fail. %s\n", envfile, exstrerr());
        return false;
    }
    EnvFileData config = currentConfig();
    if (!readEnv(fp, config)) {
        return false;
    }
    for (size_t i = 0; i < env_item_count; ++i) {
        *env_items[i].ref = config.values[i];
    }
    (void)snprintf(env.locale, sizeof(env.locale), "%s", config.locale.c_str());
    env.ui = config.ui;
    env.users = std::move(config.users);

    if (env.wnd.w < 640) {
        env.wnd.w = 640;
    }
    if (env.wnd.h < 360) {
        env.wnd.h = 360;
    }
    if (env.wnd.w > env.sm_w) {
        env.sm_w = env.wnd.w;
    }
    if (env.wnd.h > env.sm_h) {
        env.sm_h = env.wnd.h;
    }
    return true;
}

/**
 * @brief 현재 인스턴스의 변경 항목만 최신 INI에 병합한다.
 * @details 변경된 값만 병합한다. 사용자 목록에서 저장을 확인했으면 변경이
 * 없어도 최신 목록을 현재 INI 형식으로 기록한다. 목록이 동시에 다르게 편집됐으면
 * 최신 목록을 메모리에 불러와 다음 편집 때 쓸 수 있게 한다.
 * @param[in] mode 변경 항목만 저장할지 사용자 목록의 명시적 저장을 처리할지 선택.
 * @param[in] envfile 저장할 INI 경로.
 * @return 변경 없음 또는 저장 완료, 사용자 편집 충돌, 파일 오류 중 하나.
 */
EnvSaveResult saveEnv(const EnvSaveMode mode, const char* const envfile)
{
    EnvFileData current = currentConfig();
    const bool theme_changed = current.ui.theme != saved_local.ui.theme;
    const bool language_changed = current.ui.language != saved_local.ui.language;
    const bool locale_changed = current.locale != saved_local.locale;
    const bool users_changed = !sameProfiles(current.users, saved_local.users);
    if (mode == EnvSaveMode::ChangesOnly && !theme_changed && !language_changed &&
        !locale_changed && !users_changed &&
        current.values == saved_local.values) {
        return EnvSaveResult::Saved;
    }
    if (current.users.size() > max_user_profiles) {
        return EnvSaveResult::Error;
    }

    const std::string lock_path = std::string(envfile) + ".lock";
    const EnvFileLock lock(lock_path.c_str());
    if (!lock) {
        dprint1("saveEnv: cannot lock %s\n", lock_path.c_str());
        return EnvSaveResult::Error;
    }

    EnvFileData latest = default_config;
    std::ifstream input;
    errno = 0;
    input.open(envfile);
    if (input.is_open()) {
        if (!readEnv(input, latest)) {
            return EnvSaveResult::Error;
        }
        input.close();
    } else if (errno != ENOENT) {
        return EnvSaveResult::Error;
    }
    if (users_changed) {
        if (!sameProfiles(latest.users, saved_local.users) &&
            !sameProfiles(latest.users, current.users)) {
            env.users = std::move(latest.users);
            saved_local.users = env.users;
            return EnvSaveResult::UserConflict;
        }
        latest.users = current.users;
    }
    if (theme_changed) {
        latest.ui.theme = current.ui.theme;
    }
    if (language_changed) {
        latest.ui.language = current.ui.language;
    }
    if (locale_changed) {
        latest.locale = current.locale;
    }
    for (size_t i = 0; i < env_item_count; ++i) {
        if (current.values[i] != saved_local.values[i]) {
            latest.values[i] = current.values[i];
        }
    }
    if (!writeEnv(envfile, latest)) {
        return EnvSaveResult::Error;
    }
    if (mode == EnvSaveMode::ConfirmUserList && !users_changed) {
        env.users = std::move(latest.users);
        current.users = env.users;
    }
    saved_local = std::move(current);
    return EnvSaveResult::Saved;
}

} // namespace demo2
