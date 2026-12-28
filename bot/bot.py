"""Телеграм-бот «Папороть»: лунный календарь, рассылки, ответы с ИИ.

Нужен только Python 3.10+ (на Windows ещё пакет tzdata). Настройки лежат в файле .env.
"""
import calendar
import json
import math
import os
import re
import sqlite3
import threading
import time
import urllib.error
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timedelta, timezone
from pathlib import Path
from zoneinfo import ZoneInfo

HERE = Path(__file__).resolve().parent


def load_env(path):
    if path.exists():
        for line in path.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if line and not line.startswith("#") and "=" in line:
                key, value = line.split("=", 1)
                os.environ.setdefault(key.strip(), value.strip().strip("\"'"))


load_env(HERE / ".env")
TOKEN = os.getenv("BOT_TOKEN", "")
AI_KEY = os.getenv("ANTHROPIC_API_KEY", "")
AI_MODEL = os.getenv("AI_MODEL", "claude-haiku-5-5")
ADMINS = {int(x) for x in re.findall(r"\d+", os.getenv("ADMIN_IDS", ""))}
SITE = os.getenv("SITE_URL", "")
AI_LIMIT = int(os.getenv("AI_DAILY_LIMIT", "15"))
TZ = ZoneInfo(os.getenv("TIMEZONE", "Europe/Kyiv"))

# ---------- Луна (сокращённые ряды Меёса, точность фаз порядка нескольких минут) ----------
SIGNS = ["Овне", "Тельце", "Близнецах", "Раке", "Льве", "Деве",
         "Весах", "Скорпионе", "Стрельце", "Козероге", "Водолее", "Рыбах"]
PHASES = [
    ("🌑", "Новолуние", "Тишина и намерения. Время загадать, а не делать."),
    ("🌒", "Растущий серп", "Начинания, посадка, привлечение. Хорошо закладывать травяные саше."),
    ("🌓", "Первая четверть", "Решения и действия. Время убрать то, что мешает росту."),
    ("🌔", "Растущая луна", "Набор силы: защита, обереги, работа на изобилие."),
    ("🌕", "Полнолуние", "Пик силы. Расклады, благодарность, вода под лунным светом."),
    ("🌖", "Убывающая луна", "Делимся, подводим итоги, начинаем отпускать."),
    ("🌗", "Последняя четверть", "Очищение дома, окуривание, завершение споров."),
    ("🌘", "Убывающий серп", "Отдых и прощание со старым. Новое лучше отложить."),
]
MONTHS = ["Январь", "Февраль", "Март", "Апрель", "Май", "Июнь", "Июль",
          "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"]


def _sin(x):
    return math.sin(math.radians(x))


def _century(ts):
    return (ts / 86400 + 2440587.5 - 2451545) / 36525


def moon_longitude(ts):
    t = _century(ts)
    d = 297.8501921 + 445267.1114034 * t
    m = 357.5291092 + 35999.0502909 * t
    p = 134.9633964 + 477198.8675055 * t
    f = 93.272095 + 483202.0175233 * t
    return (218.3164477 + 481267.88123421 * t + 6.288774 * _sin(p) + 1.274027 * _sin(2*d - p)
            + .658314 * _sin(2*d) + .213618 * _sin(2*p) - .185116 * _sin(m) - .114332 * _sin(2*f)
            + .058793 * _sin(2*d - 2*p) + .057066 * _sin(2*d - m - p) + .053322 * _sin(2*d + p)
            + .045758 * _sin(2*d - m) - .040923 * _sin(m - p) - .03472 * _sin(d)
            - .030383 * _sin(m + p) + .015327 * _sin(2*d - 2*f)) % 360


def elongation(ts):
    t = _century(ts)
    m = 357.5291092 + 35999.0502909 * t
    sun = 280.46646 + 36000.76983 * t + 1.914602 * _sin(m) + .019993 * _sin(2*m) - .0057
    return (moon_longitude(ts) - sun) % 360


def day_info(day):
    """Фаза на календарный день; at — точное время, если четверть наступает в этот день."""
    start = datetime(day.year, day.month, day.day, tzinfo=TZ)
    nxt = day + timedelta(days=1)
    lo = start.timestamp()
    hi = datetime(nxt.year, nxt.month, nxt.day, tzinfo=TZ).timestamp()
    noon = (lo + hi) / 2
    q0, q1 = int(elongation(lo) // 90), int(elongation(hi) // 90)
    at = None
    if q0 != q1:
        while hi - lo > 20:
            mid = (lo + hi) / 2
            if int(elongation(mid) // 90) == q0:
                lo = mid
            else:
                hi = mid
        at, n = datetime.fromtimestamp(hi, TZ), q1 * 2
    else:
        n = int(elongation(noon) // 90) * 2 + 1
    lit = round((1 - math.cos(math.radians(elongation(noon)))) * 50)
    return {"n": n, "at": at, "lit": lit, "sign": SIGNS[int(moon_longitude(noon) // 30)]}


def day_text(day):
    i = day_info(day)
    icon, name, advice = PHASES[i["n"]]
    exact = f" (около {i['at']:%H:%M})" if i["at"] else ""
    return (f"{icon} {day:%d.%m.%Y}: {name}{exact}\n"
            f"Луна в {i['sign']}, освещено {i['lit']}%\n\nПо традиции: {advice}")


def month_text(year, month):
    lines = [f"{MONTHS[month - 1]} {year}", ""]
    for d in range(1, calendar.monthrange(year, month)[1] + 1):
        i = day_info(datetime(year, month, d).date())
        if i["at"]:
            icon, name, _ = PHASES[i["n"]]
            lines.append(f"{icon} {d} число, {i['at']:%H:%M}: {name}, Луна в {i['sign']}")
    return "\n".join(lines)


# ---------- База ----------
class Store:
    def __init__(self, path):
        self.db = sqlite3.connect(path, check_same_thread=False, isolation_level=None)
        self.lock = threading.Lock()
        self.run("CREATE TABLE IF NOT EXISTS users(id INTEGER PRIMARY KEY, active INTEGER DEFAULT 1,"
                 "daily TEXT, last_sent TEXT, news INTEGER DEFAULT 0)")
        self.run("CREATE TABLE IF NOT EXISTS ai(id INTEGER, day TEXT, n INTEGER, PRIMARY KEY(id, day))")
        self.run("CREATE TABLE IF NOT EXISTS meta(k TEXT PRIMARY KEY, v TEXT)")

    def run(self, sql, *args):
        with self.lock:
            return self.db.execute(sql, args).fetchall()

    def touch(self, uid):
        self.run("INSERT INTO users(id) VALUES(?) ON CONFLICT(id) DO UPDATE SET active=1", uid)

    def take_ai(self, uid, day):
        """Списывает один вопрос; False, если лимит на сегодня исчерпан."""
        return bool(self.run("INSERT INTO ai VALUES(?,?,1) ON CONFLICT(id,day) DO UPDATE SET n=n+1 "
                             "WHERE n<? RETURNING n", uid, day, AI_LIMIT))

    def give_back(self, uid, day):
        self.run("UPDATE ai SET n=n-1 WHERE id=? AND day=? AND n>0", uid, day)


# ---------- Сеть ----------
def post(url, data, headers=None, timeout=60):
    req = urllib.request.Request(url, json.dumps(data).encode(),
                                 {"Content-Type": "application/json", **(headers or {})})
    with urllib.request.urlopen(req, timeout=timeout) as res:
        return json.load(res)


def tg(method, **data):
    for _ in range(4):
        try:
            return post(f"https://api.telegram.org/bot{TOKEN}/{method}", data)["result"]
        except urllib.error.HTTPError as e:
            if e.code != 429:
                raise
            body = json.loads(e.read() or b"{}")
            time.sleep(body.get("parameters", {}).get("retry_after", 3) + 1)
    raise RuntimeError("Telegram просит подождать")


def send(uid, text, **extra):
    for i in range(0, len(text), 4000):
        tg("sendMessage", chat_id=uid, text=text[i:i + 4000], **extra)


SYSTEM = """Ты — помощник сообщества «Папороть» для ведьм, магов и всех, кому близка практика.
Отвечай на языке собеседника, тепло и коротко, до 150 слов, простым текстом без разметки.
Темы: таро, руны, травы, луна, обряды, фольклор, астрология, нумерология.
Говори о магии как о традиции и символах, не обещай результат и не утверждай, что магия доказана.
Не пугай порчей, проклятиями и плохой судьбой.
Не помогай с обрядами во вред или для подчинения другого человека; предложи защиту или работу с собой.
Не советуй принимать травы внутрь и не заменяй врача, юриста или психолога. Называй ядовитые травы ядовитыми.
Если человек говорит о самоубийстве, самоповреждении или опасности, отложи магию: ответь с заботой,
спроси, в безопасности ли он сейчас, и предложи обратиться к близким и в экстренную службу (112).
Сегодняшняя луна: """


def ask_ai(question):
    data = post("https://api.anthropic.com/v1/messages",
                {"model": AI_MODEL, "max_tokens": 900,
                 "system": SYSTEM + day_text(datetime.now(TZ).date()),
                 "messages": [{"role": "user", "content": question[:2000]}]},
                {"x-api-key": AI_KEY, "anthropic-version": "2023-06-01"}, 90)
    return "".join(b.get("text", "") for b in data["content"] if b.get("type") == "text").strip()


# ---------- Команды ----------
KEYS = {"keyboard": [["🌙 Луна сегодня", "🗓 Фазы месяца"], ["🔔 Рассылка", "🌿 Задать вопрос"]],
        "resize_keyboard": True}
BUTTONS = {"🌙 Луна сегодня": "/moon", "🗓 Фазы месяца": "/month",
           "🔔 Рассылка": "/daily", "🌿 Задать вопрос": "/ask"}
HELP = ("Что я умею:\n/moon — луна сегодня\n/month — фазы этого месяца\n"
        "/daily 09:00 — присылать луну каждый день в это время\n/news — новости сообщества: вкл/выкл\n"
        "/stop — отключить все рассылки\n\nИли просто напишите вопрос о таро, рунах, травах, обрядах. "
        "Отвечает ИИ (сервис Anthropic получает текст вопроса), поэтому не пишите личные данные.")


def parse_time(text):
    m = re.fullmatch(r"([01]?\d|2[0-3])[:.]([0-5]\d)", text.strip())
    return f"{int(m[1]):02}:{m[2]}" if m else None


def broadcast(store, admin, text):
    ok = 0
    for (uid,) in store.run("SELECT id FROM users WHERE active=1 AND news=1"):
        ok += deliver(store, uid, text)
        time.sleep(.05)
    send(admin, f"Рассылка завершена. Доставлено: {ok}.")


def deliver(store, uid, text):
    try:
        send(uid, text)
        return True
    except urllib.error.HTTPError as e:
        if e.code == 403:  # человек заблокировал бота
            store.run("UPDATE users SET active=0 WHERE id=?", uid)
    except Exception as e:
        print("Не доставлено:", type(e).__name__)
    return False


def handle(store, msg, pool):
    uid, text = msg["chat"]["id"], (msg.get("text") or "").strip()
    if msg["chat"].get("type") != "private":
        return
    if not text:
        return send(uid, "Я понимаю только текст.")
    store.touch(uid)
    now = datetime.now(TZ)
    head, _, arg = BUTTONS.get(text, text).partition(" ")
    cmd, arg = head.split("@")[0].lower(), arg.strip()

    if cmd == "/start":
        site = f"\n\nКаталог мастеров и круг: {SITE}" if SITE else ""
        send(uid, "🌿 Добро пожаловать в Папороть.\n\n" + HELP + site, reply_markup=KEYS)
    elif cmd == "/help":
        send(uid, HELP, reply_markup=KEYS)
    elif cmd == "/moon":
        send(uid, day_text(now.date()))
    elif cmd == "/month":
        send(uid, month_text(now.year, now.month))
    elif cmd == "/daily":
        at = parse_time(arg)
        if at:
            # если время сегодня уже прошло, первая отправка завтра
            sent = str(now.date()) if at <= f"{now:%H:%M}" else None
            store.run("UPDATE users SET daily=?, last_sent=? WHERE id=?", at, sent, uid)
            send(uid, f"Готово, буду присылать луну каждый день в {at} ({TZ.key}). Отключить: /stop")
        else:
            send(uid, "Напишите время, например: /daily 09:00\nОтключить рассылки: /stop")
    elif cmd == "/news":
        on = store.run("UPDATE users SET news=1-news WHERE id=? RETURNING news", uid)[0][0]
        send(uid, "Новости сообщества включены." if on else "Новости сообщества отключены.")
    elif cmd == "/stop":
        store.run("UPDATE users SET daily=NULL, news=0 WHERE id=?", uid)
        send(uid, "Все рассылки отключены.")
    elif cmd == "/id":
        send(uid, f"Ваш ID: {uid}")
    elif cmd in ("/broadcast", "/confirm", "/stats") and uid in ADMINS:
        n = store.run("SELECT count(*) FROM users WHERE active=1 AND news=1")[0][0]
        if cmd == "/stats":
            total = store.run("SELECT count(*) FROM users WHERE active=1")[0][0]
            daily = store.run("SELECT count(*) FROM users WHERE active=1 AND daily IS NOT NULL")[0][0]
            send(uid, f"Пользователей: {total}\nЛуна каждый день: {daily}\nНовости: {n}")
        elif cmd == "/broadcast":
            if not arg:
                return send(uid, "Напишите: /broadcast текст новости")
            store.run("INSERT OR REPLACE INTO meta VALUES(?,?)", f"draft{uid}", arg)
            send(uid, f"Получателей: {n}. Так будет выглядеть новость:\n\n{arg}\n\nОтправить: /confirm")
        else:
            draft = store.run("DELETE FROM meta WHERE k=? RETURNING v", f"draft{uid}")
            if draft:
                pool.submit(broadcast, store, uid, draft[0][0])
            else:
                send(uid, "Нет новости для отправки.")
    elif cmd == "/ask" and not arg:
        send(uid, "Напишите вопрос одним сообщением.")
    elif cmd.startswith("/") and cmd != "/ask":
        send(uid, "Не знаю такой команды. Список: /help")
    elif not AI_KEY:
        send(uid, "Ответы на вопросы пока не подключены.")
    elif not store.take_ai(uid, str(now.date())):
        send(uid, f"На сегодня лимит {AI_LIMIT} вопросов. Возвращайтесь завтра.")
    else:
        try:
            tg("sendChatAction", chat_id=uid, action="typing")
            answer = ask_ai(arg if cmd == "/ask" else text)
            if not answer:
                raise ValueError("пустой ответ")
        except Exception as e:
            print("Ошибка ИИ:", type(e).__name__, getattr(e, "code", ""))
            store.give_back(uid, str(now.date()))
            answer = "Сейчас не получается ответить. Попробуйте чуть позже."
        send(uid, answer)


def send_due(store, now):
    today = str(now.date())
    due = store.run("SELECT id FROM users WHERE active=1 AND daily<=? AND (last_sent IS NULL OR last_sent<>?)",
                    f"{now:%H:%M}", today)
    text = day_text(now.date()) if due else ""
    for (uid,) in due:
        store.run("UPDATE users SET last_sent=? WHERE id=?", today, uid)
        deliver(store, uid, text)
        time.sleep(.05)


def scheduler(store):
    while True:
        try:
            send_due(store, datetime.now(TZ))
        except Exception as e:
            print("Ошибка рассылки:", type(e).__name__)
        time.sleep(20)


def safe(store, msg, pool):
    try:
        handle(store, msg, pool)
    except Exception as e:
        print("Ошибка сообщения:", type(e).__name__, getattr(e, "code", ""))


def main():
    if not TOKEN:
        raise SystemExit("Впишите BOT_TOKEN в файл .env")
    store = Store(os.getenv("DB_PATH", str(HERE / "paporot.db")))
    pool = ThreadPoolExecutor(8)
    print("Бот запущен: @" + tg("getMe")["username"])
    tg("setMyCommands", commands=[{"command": c, "description": d} for c, d in [
        ("moon", "Луна сегодня"), ("month", "Фазы месяца"), ("daily", "Луна каждый день"),
        ("news", "Новости сообщества"), ("stop", "Отключить рассылки"), ("help", "Помощь")]])
    threading.Thread(target=scheduler, args=(store,), daemon=True).start()
    offset = 0
    while True:
        try:
            for u in tg("getUpdates", offset=offset, timeout=40, allowed_updates=["message"]):
                offset = u["update_id"] + 1
                if "message" in u:
                    pool.submit(safe, store, u["message"], pool)
        except Exception as e:
            print("Нет связи с Telegram:", type(e).__name__, getattr(e, "code", ""))
            time.sleep(5)


if __name__ == "__main__":
    main()
