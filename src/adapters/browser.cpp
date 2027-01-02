#include "browser.hpp"
#include "secrets.hpp"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <csignal>
#include <unistd.h>
namespace live {
namespace {
constexpr int pause = 150;
constexpr int slowest = 20000;
constexpr int launching = 60000;
constexpr int phone = 390;
const QString nowhere = "http:"
                        "//127.0.0.1:9";
constexpr qsizetype most = 64 << 20;
const QString finder = R"js(function(kind, what, where) {
  const flat = text => (text || '').replace(/\s+/g, ' ').trim()
  const low = text => flat(text).toLowerCase()
  const all = (root, out) => {
    for (const el of root.querySelectorAll('*')) { out.push(el); if (el.shadowRoot) all(el.shadowRoot, out) }
    return out
  }
  const shown = el => {
    const box = el.getBoundingClientRect(), style = getComputedStyle(el)
    return box.width > 0 && box.height > 0 && style.visibility === 'visible' && Number(style.opacity) > 0.05
  }
  const names = el => {
    const labels = [...(el.labels || [])].map(label => label.innerText)
    const by = (el.getAttribute('aria-labelledby') || '').split(' ').filter(id => id).map(id => el.getRootNode().getElementById?.(id)?.innerText)
    const push = el.tagName === 'INPUT' && ['submit', 'button', 'reset'].includes(el.type) ? [el.value] : []
    return [el.getAttribute('aria-label'), ...by, ...labels, ...push, el.placeholder, el.title, el.alt].map(low).filter(name => name)
  }
  if (!document.body) return { miss: 'The page is empty.' }
  const everything = all(document, [])
  if (kind === 'see' || kind === 'unsee') {
    const text = [document.body.innerText, ...everything.filter(el => el.shadowRoot).map(el => [...el.shadowRoot.children].map(child => child.innerText).join(' ')),
      ...everything.filter(el => /^(INPUT|TEXTAREA)$/.test(el.tagName) && el.type !== 'password' && shown(el)).map(el => el.value)].join(' ')
    return { there: low(text).includes(low(what)) }
  }
  const field = kind !== 'click'
  const wanted = low(field ? where : what)
  const fits = el => field ? kind === 'choose' ? el.tagName === 'SELECT' : el.isContentEditable || el.tagName === 'TEXTAREA' || el.tagName === 'INPUT' && !['submit', 'button', 'reset', 'checkbox', 'radio', 'hidden', 'file', 'image'].includes(el.type)
    : el.matches('a,button,summary,input,label,option,[role],[onclick],[tabindex]')
  const usable = everything.filter(el => fits(el) && shown(el))
  const called = el => field ? names(el) : [...names(el), low(el.innerText)]
  let hit = usable.find(el => called(el).includes(wanted)) || usable.filter(el => called(el).some(name => name.includes(wanted))).sort((a, b) => low(a.innerText).length - low(b.innerText).length)[0]
  if (!hit && !field) hit = everything.filter(el => shown(el) && low(el.innerText) === wanted).pop()
  if (!hit) return { miss: 'It isn\'t on the page.' }
  if (hit.disabled || hit.getAttribute('aria-disabled') === 'true') return { miss: 'It\'s switched off.' }
  hit.scrollIntoView({ block: 'center', inline: 'center', behavior: 'instant' })
  if (kind === 'choose') {
    const option = [...hit.options].find(entry => low(entry.text) === low(what))
    if (!option) return { miss: 'That choice isn\'t in the list.' }
    hit.value = option.value
    hit.dispatchEvent(new Event('input', { bubbles: true }))
    hit.dispatchEvent(new Event('change', { bubbles: true }))
    return { done: true }
  }
  const box = hit.getBoundingClientRect()
  const x = box.left + box.width / 2, y = box.top + box.height / 2
  let top = document.elementFromPoint(x, y)
  while (top?.shadowRoot) { const inner = top.shadowRoot.elementFromPoint(x, y); if (!inner || inner === top) break; top = inner }
  const near = (a, b) => { for (let el = a; el; el = el.parentNode || el.host) if (el === b) return true; return false }
  if (!top || !near(top, hit) && !near(hit, top) && ![...(hit.labels || [])].some(label => near(top, label))) return { miss: 'Something is covering it.' }
  return { x, y }
})js";
const QString teller = R"js(function() {
  const flat = text => (text || '').replace(/[ \t]+/g, ' ').replace(/\s*\n\s*/g, '\n').trim()
  const all = (root, out) => {
    for (const el of root.querySelectorAll('*')) { out.push(el); if (el.shadowRoot) all(el.shadowRoot, out) }
    return out
  }
  const shown = el => {
    const box = el.getBoundingClientRect(), style = getComputedStyle(el)
    return box.width > 0 && box.height > 0 && style.visibility === 'visible'
  }
  const named = el => flat(el.getAttribute('aria-label') || el.labels?.[0]?.innerText || el.innerText || el.placeholder || el.title || (/^(submit|button|reset)$/.test(el.type) ? el.value : '')).split('\n').join(' ').slice(0, 80)
  const everything = document.body ? all(document, []).filter(shown) : []
  const pick = (test, more) => everything.filter(test).map(el => ({ name: named(el), ...more?.(el) })).filter(el => el.name).slice(0, 30)
  const pushes = el => el.matches('a,button,summary,[role=button],input[type=submit],input[type=button],input[type=checkbox],input[type=radio]')
  const text = [document.body?.innerText, ...everything.filter(el => el.shadowRoot).map(el => [...el.shadowRoot.children].map(child => child.innerText).join(' '))].join('\n')
  return {
    page: location.pathname + location.search, title: document.title, text: flat(text).slice(0, 2500),
    click: pick(pushes, el => el.disabled ? { off: true } : {}),
    type: pick(el => el.tagName === 'TEXTAREA' || el.tagName === 'INPUT' && !pushes(el) && !['hidden', 'file', 'image', 'reset'].includes(el.type), el => el.type === 'password' ? {} : { has: String(el.value).slice(0, 80) }),
    choose: pick(el => el.tagName === 'SELECT', el => ({ from: [...el.options].slice(0, 12).map(option => flat(option.text)) }))
  }
})js";
const QString offerer = R"js(function(origin) {
  const flat = text => (text || '').replace(/\s+/g, ' ').trim()
  const shown = el => {
    const box = el.getBoundingClientRect(), style = getComputedStyle(el)
    return box.width > 0 && box.height > 0 && style.visibility === 'visible' && Number(style.opacity) > 0.05
  }
  if (location.origin !== origin) return { away: true, choices: [] }
  const all = document.body ? [...document.body.querySelectorAll('*')].filter(el => !/^(SCRIPT|STYLE|TEMPLATE)$/.test(el.tagName) && shown(el)) : []
  const named = el => flat(el.getAttribute('aria-label') || el.labels?.[0]?.innerText || el.innerText || el.placeholder || el.title || (/^(submit|button|reset)$/.test(el.type) ? el.value : ''))
  const inside = el => !el.href || new URL(el.href, location.href).origin === origin && el.target !== '_blank' && !el.hasAttribute('download')
  const choices = [], known = new Set()
  for (const el of all) {
    if (choices.length >= 60) break
    const name = named(el)
    if (!name || name.length > 80 || name.includes('"') || el.disabled || el.getAttribute('aria-disabled') === 'true' || known.has(el.tagName + name)) continue
    known.add(el.tagName + name)
    if (el.tagName === 'SELECT') choices.push({ kind: 'choose', name, from: [...el.options].filter(option => !option.disabled).slice(0, 12).map(option => flat(option.text)).filter(text => text && !text.includes('"')) })
    else if (el.matches('button,a[href],summary,[role=button],[role=tab],[role=menuitem],[onclick],input[type=submit],input[type=button],input[type=reset],input[type=checkbox],input[type=radio]')) { if (inside(el)) choices.push({ kind: 'click', name }) }
    else if (el.tagName === 'TEXTAREA' || el.isContentEditable || el.tagName === 'INPUT' && !/^(hidden|file|image|color|range)$/.test(el.type)) { if (!el.readOnly) choices.push({ kind: 'type', name }) }
  }
  const pictures = all.some(el => /^(IMG|SVG|CANVAS|VIDEO|INPUT|TEXTAREA|SELECT|IFRAME)$/i.test(el.tagName))
  return { blank: document.readyState === 'complete' && !flat(document.body?.innerText) && !pictures, choices }
})js";
const std::map<QString, std::pair<QString, int>> keys{
    {"enter", {"Enter", 13}},    {"tab", {"Tab", 9}},           {"escape", {"Escape", 27}},
    {"space", {" ", 32}},        {"up", {"ArrowUp", 38}},       {"down", {"ArrowDown", 40}},
    {"left", {"ArrowLeft", 37}}, {"right", {"ArrowRight", 39}}, {"backspace", {"Backspace", 8}}};
}
QString Browser::find() {
    for (const auto &root : {QString("/Applications/"), QDir::homePath() + "/Applications/"})
        for (const auto &name : {"Google Chrome", "Chromium", "Microsoft Edge", "Brave Browser"})
            if (const auto path = root + name + ".app/Contents/MacOS/" + name;
                QFileInfo(path).isExecutable())
                return path;
    return {};
}
Chrome::Chrome() {
    QProcessEnvironment env;
    env.insert("PATH", "/usr/bin:/bin");
    env.insert("HOME", profile.path());
    env.insert("TMPDIR", profile.path());
    process->setProcessEnvironment(env);
    process->setChildProcessModifier([] { ::setpgid(0, 0); });
    connect(process.get(), &QProcess::readyReadStandardOutput, this, [this] {
        heard += process->readAllStandardOutput();
        for (qsizetype end = heard.indexOf('\0'); end >= 0; end = heard.indexOf('\0')) {
            const auto message = QJsonDocument::fromJson(heard.left(end)).object();
            heard.remove(0, end + 1);
            hear(message);
        }
        if (heard.size() > most)
            process->kill();
    });
    connect(process.get(), &QProcess::finished, this, &Chrome::gone);
    connect(process.get(), &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            gone();
    });
    process->start("/bin/sh",
                   {"-c",
                    "exec \"$@\" 3<&0 4>&1 </dev/null >/dev/null 2>&1",
                    "browser",
                    Browser::find(),
                    "--headless=new",
                    "--remote-debugging-pipe",
                    "--user-data-dir=" + profile.path() + "/data",
                    "--no-first-run",
                    "--no-default-browser-check",
                    "--disable-gpu",
                    "--disable-breakpad",
                    "--disable-crash-reporter",
                    "--use-mock-keychain",
                    "--password-store=basic",
                    "--disable-background-networking",
                    "--disable-component-update",
                    "--disable-updater-scheduler",
                    "--disable-sync",
                    "--disable-extensions",
                    "--mute-audio",
                    "--force-webrtc-ip-handling-policy=disable_non_proxied_udp",
                    "--proxy-server=" + nowhere,
                    "--proxy-bypass-list=<-loopback>",
                    "--host-resolver-rules=MAP * ~NOTFOUND , EXCLUDE localhost , EXCLUDE 127.0.0.1",
                    "--window-size=1280,800",
                    "about:blank"});
}
Chrome::~Chrome() {
    dead = true;
    process->disconnect(this);
    if (process->state() == QProcess::NotRunning)
        return;
    const auto family = static_cast<pid_t>(process->processId());
    if (family <= 1 || ::kill(-family, SIGKILL) != 0)
        process->kill();
    if (process->waitForFinished(1500))
        return;
    auto *late = process.release();
    connect(late, &QProcess::finished, late, &QObject::deleteLater);
}
void Chrome::gone() {
    if (dead)
        return;
    dead = true;
    waiting.clear();
    emit died();
}
int Chrome::send(QJsonObject message, Then then) {
    if (dead)
        return 0;
    message["id"] = ++last;
    if (then)
        waiting[last] = std::move(then);
    process->write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\0');
    return last;
}
void Chrome::forget(const std::set<int> &asked) {
    for (const int id : asked)
        waiting.erase(id);
}
void Chrome::hear(const QJsonObject &message) {
    spoke = true;
    if (const auto found = waiting.find(message["id"].toInt()); found != waiting.end()) {
        const auto then = std::move(found->second);
        waiting.erase(found);
        return then(message["result"].toObject());
    }
    if (!message["sessionId"].toString().isEmpty())
        emit told(message);
}
Browser::Browser(int patience, std::shared_ptr<Chrome> with)
    : chrome(std::move(with)), tries(patience / pause), beat(pause) {
    timeout.setSingleShot(true);
    connect(&timeout, &QTimer::timeout, this, &Browser::overdue);
}
Browser::~Browser() {
    if (!chrome)
        return;
    chrome->disconnect(this);
    chrome->forget(asked);
    if (!context.isEmpty())
        chrome->send({{"method", "Target.disposeBrowserContext"},
                      {"params", QJsonObject{{"browserContextId", context}}}},
                     {});
}
void Browser::start(int port) {
    host = "localhost:" + QString::number(port);
    origin = "http://" + host;
    attach();
    fresh();
}
void Browser::attach() {
    if (!chrome || !chrome->alive())
        chrome = std::make_shared<Chrome>();
    connect(chrome.get(), &Chrome::told, this, &Browser::hear);
    connect(chrome.get(), &Chrome::died, this, [this] {
        timeout.stop();
        emit died();
    });
}
void Browser::overdue() {
    if (!opening)
        return done(false, "The page took too long.");
    chrome->giveUp();
    if (replaced)
        return emit died();
    replaced = true;
    chrome->disconnect(this);
    chrome->forget(asked);
    context.clear();
    attach();
    fresh();
}
void Browser::send(const QString &method, const QJsonObject &params, Then then) {
    QJsonObject message{{"method", method}, {"params", params}};
    if (!method.startsWith("Target.") && !method.startsWith("Browser."))
        message["sessionId"] = session;
    if (!then) {
        chrome->send(message, {});
        return;
    }
    const auto reply = std::make_shared<const Then>(std::move(then));
    const auto mine = std::make_shared<int>(0);
    *mine = chrome->send(message, [this, reply, mine](const QJsonObject &result) {
        asked.erase(*mine);
        (*reply)(result);
    });
    asked.insert(*mine);
}
void Browser::hear(const QJsonObject &message) {
    if (message["sessionId"].toString() != session)
        return;
    const auto method = message["method"].toString();
    const auto params = message["params"].toObject();
    if (params["frameId"].toString() == page) {
        if (method == "Page.frameRequestedNavigation" || method == "Page.frameStartedLoading")
            loading = true;
        else if (method == "Page.frameStoppedLoading")
            loading = false;
    }
    if (method == "Page.javascriptDialogOpening")
        send("Page.handleJavaScriptDialog", {{"accept", true}}, {});
    else if (method == "Runtime.exceptionThrown" && errors.size() < 5) {
        const auto thrown = params["exceptionDetails"].toObject();
        const auto text =
            thrown["exception"].toObject()["description"].toString(thrown["text"].toString());
        static const QRegularExpression offline(
            "Failed to fetch|NetworkError|Load failed|network error|imported module",
            QRegularExpression::CaseInsensitiveOption);
        if (!hurried || !(thrown["text"].toString() + " " + text).contains(offline))
            errors.append(hush(text.section('\n', 0, 0)).left(200));
    } else if (method == "Network.responseReceived" && errors.size() < 5) {
        const auto answer = params["response"].toObject();
        if (const int status = answer["status"].toInt();
            status >= 500 && answer["url"].toString().startsWith(origin + "/"))
            errors.append("The project answered with error " + QString::number(status) + ".");
    }
}
void Browser::fresh() {
    ++turn;
    opening = true;
    timeout.start(chrome->awake() ? slowest : launching);
    small = false;
    loading = false;
    errors.clear();
    chrome->forget(asked);
    asked.clear();
    const auto old = context;
    send("Target.createBrowserContext",
         {{"disposeOnDetach", true},
          {"proxyServer", nowhere},
          {"proxyBypassList", "<-loopback>;" + host}},
         [this](const QJsonObject &made) {
             context = made["browserContextId"].toString();
             send("Browser.setDownloadBehavior", {{"behavior", "deny"}, {"browserContextId", context}},
                  {});
             send("Target.createTarget", {{"url", "about:blank"}, {"browserContextId", context}},
                  [this](const QJsonObject &target) {
                      page = target["targetId"].toString();
                      send("Target.attachToTarget", {{"targetId", page}, {"flatten", true}},
                           [this](const QJsonObject &joined) {
                               session = joined["sessionId"].toString();
                               send("Page.enable", {}, {});
                               if (hurried)
                                   send("Network.enable", {}, {});
                               send("Runtime.enable", {}, [this](const QJsonObject &) {
                                   opening = false;
                                   timeout.stop();
                                   emit opened();
                               });
                           });
                  });
         });
    if (!old.isEmpty())
        send("Target.disposeBrowserContext", {{"browserContextId", old}}, {});
}
void Browser::done(bool ok, const QString &note) {
    timeout.stop();
    ++turn;
    emit acted(ok, note);
}
void Browser::ask(const QString &script, const QJsonArray &args, const Then &then) {
    const auto reply = std::make_shared<const Then>(then);
    send("Page.createIsolatedWorld", {{"frameId", page}, {"worldName", "factory"}},
         [this, script, args, reply](const QJsonObject &world) {
             const auto place = world["executionContextId"].toInt();
             if (!place)
                 return (*reply)({});
             QJsonArray values;
             for (const auto &arg : args)
                 values.append(QJsonObject{{"value", arg}});
             send("Runtime.callFunctionOn",
                  {{"functionDeclaration", script},
                   {"executionContextId", place},
                   {"arguments", values},
                   {"awaitPromise", true},
                   {"returnByValue", true}},
                  [reply](const QJsonObject &said) {
                      (*reply)(said["result"].toObject()["value"].toObject());
                  });
         });
}
void Browser::rest(int left, int mine) {
    QTimer::singleShot(beat, this, [this, left, mine] {
        if (mine != turn)
            return;
        if (loading && left > 0)
            return rest(left - 1, mine);
        done(true);
    });
}
void Browser::shrink() {
    small = true;
    const int mine = turn;
    send("Emulation.setDeviceMetricsOverride",
         {{"width", phone}, {"height", 844}, {"deviceScaleFactor", 2}, {"mobile", true}},
         [this, mine](const QJsonObject &) {
             if (mine == turn)
                 done(true);
         });
}
void Browser::measure(int left, int mine) {
    ask("function(phone) { const page = document.scrollingElement || document.documentElement; "
        "return { fits: page.scrollWidth <= (phone || page.clientWidth) + 1 } }",
        {small ? phone : 0}, [this, left, mine](const QJsonObject &seen) {
            if (mine != turn)
                return;
            if (seen["fits"].toBool())
                return done(true);
            if (left <= 0)
                return done(false,
                            "The page is wider than the screen, so you'd have to scroll sideways.");
            QTimer::singleShot(beat, this, [this, left, mine] {
                if (mine == turn)
                    measure(left - 1, mine);
            });
        });
}
void Browser::hurry() {
    hurried = true;
    beat = 10;
    tries = 30;
}
void Browser::offer() {
    ask(offerer, {origin}, [this](const QJsonObject &seen) { emit offered(seen); });
}
void Browser::read() {
    ask(teller, {},
        [this](const QJsonObject &screen) { emit told(hush(QJsonValue(screen)).toObject()); });
}
void Browser::press(const QString &key, const Then &then) {
    const auto &[name, code] = keys.at(key);
    QJsonObject down{{"type", "keyDown"},
                     {"key", name},
                     {"code", name == " " ? "Space" : name},
                     {"windowsVirtualKeyCode", code}};
    auto up = down;
    up["type"] = "keyUp";
    if (key == "enter")
        down["text"] = "\r";
    if (key == "space")
        down["text"] = " ";
    send("Input.dispatchKeyEvent", down, {});
    send("Input.dispatchKeyEvent", up, then);
}
void Browser::tap(double x, double y, const Then &then) {
    QJsonObject mouse{{"type", "mouseMoved"}, {"x", x}, {"y", y}};
    send("Input.dispatchMouseEvent", mouse, {});
    mouse["button"] = "left";
    mouse["clickCount"] = 1;
    mouse["type"] = "mousePressed";
    send("Input.dispatchMouseEvent", mouse, {});
    mouse["type"] = "mouseReleased";
    send("Input.dispatchMouseEvent", mouse, then);
}
void Browser::look(const Act &act, int left, int mine) {
    static const std::map<Act::Kind, QString> kinds{{Act::click, "click"},
                                                    {Act::type, "type"},
                                                    {Act::choose, "choose"},
                                                    {Act::see, "see"},
                                                    {Act::unsee, "unsee"}};
    ask(finder, {kinds.at(act.kind), act.what, act.where}, [=, this](const QJsonObject &seen) {
        if (mine != turn)
            return;
        const auto finish = [this, mine](const QJsonObject &) { rest(tries, mine); };
        if (act.kind == Act::see || act.kind == Act::unsee) {
            if (seen.contains("there") && seen["there"].toBool() == (act.kind == Act::see))
                return done(true);
        } else if (seen["done"].toBool())
            return done(true);
        else if (seen.contains("x"))
            return tap(seen["x"].toDouble(), seen["y"].toDouble(), [=, this](const QJsonObject &went) {
                if (act.kind == Act::click)
                    return finish(went);
                send("Input.dispatchKeyEvent",
                     {{"type", "keyDown"}, {"commands", QJsonArray{"selectAll"}}}, {});
                send("Input.insertText", {{"text", act.what}}, finish);
            });
        if (left > 0) {
            QTimer::singleShot(beat, this, [=, this] {
                if (mine == turn)
                    look(act, left - 1, mine);
            });
            return;
        }
        done(false, act.kind == Act::see     ? "It never appeared."
                    : act.kind == Act::unsee ? "It's still there."
                                             : seen["miss"].toString("The page didn't answer."));
    });
}
void Browser::act(const Act &act) {
    const int mine = ++turn;
    timeout.start(slowest);
    if (act.kind == Act::press)
        return press(act.what, [this, mine](const QJsonObject &) { rest(tries, mine); });
    if (act.kind == Act::phone)
        return shrink();
    if (act.kind == Act::fits)
        return measure(tries, mine);
    if (act.kind == Act::call)
        return call(act, mine);
    if (act.kind != Act::open)
        return look(act, tries, mine);
    if (!act.what.startsWith('/'))
        return done(false, "Only the project's own pages can be opened.");
    send("Page.navigate", {{"url", origin + act.what}}, [this, mine](const QJsonObject &went) {
        if (mine != turn)
            return;
        if (went.contains("errorText"))
            return done(false, "The project didn't answer.");
        settle(mine);
    });
}
void Browser::call(const Act &act, int mine) {
    const auto fine = [this, mine](const QJsonObject &went) {
        if (mine == turn && went.contains("errorText"))
            done(false, "The project didn't answer.");
        return mine == turn && !went.contains("errorText");
    };
    send("Page.navigate", {{"url", origin + "/robots.txt"}},
         [this, act, mine, fine](const QJsonObject &went) {
             if (!fine(went))
                 return;
             ask(R"js(async function(method, path, body) {
  try {
    const headers = body ? { 'content-type': 'application/json' } : {}
    const answer = await fetch(path, { method, headers, body: body || undefined })
    let text = await answer.text()
    try { text = JSON.stringify(JSON.parse(text), null, 2).replace(/"/g, '') } catch {}
    return { status: answer.status, text: text.slice(0, 20000) }
  } catch {
    return { status: 0 }
  }
})js",
                 {act.what, act.where, act.body}, [this, mine, fine](const QJsonObject &seen) {
                     if (mine != turn)
                         return;
                     const int status = seen["status"].toInt();
                     if (!status || status >= 500)
                         return done(false, status ? "The project answered with error " +
                                                         QString::number(status) + "."
                                                   : "The project didn't answer.");
                     const auto text =
                         "Answered " + QString::number(status) + "\n" + seen["text"].toString();
                     send("Page.navigate",
                          {{"url", "data:text/plain;charset=utf-8;base64," +
                                       QString::fromLatin1(text.toUtf8().toBase64())}},
                          [this, mine, fine](const QJsonObject &shown) {
                              if (fine(shown))
                                  settle(mine);
                          });
                 });
         });
}
void Browser::settle(int mine) {
    ask(R"js(function() {
  const seen = performance.getEntriesByType('navigation')[0]
  return { loaded: document.readyState === 'complete', status: seen ? seen.responseStatus : 0 }
})js",
        {}, [this, mine](const QJsonObject &seen) {
            if (mine != turn)
                return;
            if (const int status = seen["status"].toInt(); status >= 500)
                return done(false, "The page answered with error " + QString::number(status) + ".");
            if (seen["loaded"].toBool())
                return done(true);
            QTimer::singleShot(beat, this, [this, mine] {
                if (mine == turn)
                    settle(mine);
            });
        });
}
void Browser::snap() {
    send("Page.captureScreenshot", {{"format", "png"}}, [this](const QJsonObject &taken) {
        emit pictured(QByteArray::fromBase64(taken["data"].toString().toLatin1()));
    });
}
}
