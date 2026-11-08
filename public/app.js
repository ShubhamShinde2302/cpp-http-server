const { useState: state, useEffect } = React;
const today = new Date(Date.now() - (/* @__PURE__ */ new Date()).getTimezoneOffset() * 6e4).toISOString().slice(0, 10);
const current = today.slice(0, 7);
const money = (n) => (n / 100).toLocaleString("en-IN", { style: "currency", currency: "INR", minimumFractionDigits: n % 100 ? 2 : 0 });
const categories = { expense: ["Food", "Housing", "Transport", "Shopping", "Bills", "Health", "Leisure", "Education", "Other"], income: ["Salary", "Freelance", "Interest", "Gift", "Other"] };
const colors = ["#187963", "#f9ad66", "#8486de", "#ed7e79", "#9fc956", "#55aacc", "#e2c451", "#ac85b7", "#94a3b8"];
function shift(month, n) {
  const d = /* @__PURE__ */ new Date(month + "-01T12:00Z");
  d.setUTCMonth(d.getUTCMonth() + n);
  return d.toISOString().slice(0, 7);
}
const monthName = (m) => (/* @__PURE__ */ new Date(m + "-01T12:00Z")).toLocaleString("en-IN", { month: "long", year: "numeric" });
async function api(path, method = "GET", body) {
  const res = await fetch("/api/" + path, { method, headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) });
  const data = await res.json();
  if (!res.ok) throw Object.assign(new Error(data.error), { code: res.status });
  return data;
}
function Logo() {
  return /* @__PURE__ */ React.createElement("strong", { className: "logo" }, /* @__PURE__ */ React.createElement("i", null, "\u25E9"), " Mintline");
}
function Login({ reload }) {
  const [signup, set] = state(true), [error, fail] = state(""), [busy, wait] = state(false);
  async function submit(e) {
    e.preventDefault();
    wait(true);
    fail("");
    try {
      await api(signup ? "register" : "login", "POST", Object.fromEntries(new FormData(e.target)));
      await reload();
    } catch (e2) {
      fail(e2.message);
    } finally {
      wait(false);
    }
  }
  return /* @__PURE__ */ React.createElement("main", { className: "login" }, /* @__PURE__ */ React.createElement("section", { className: "intro" }, /* @__PURE__ */ React.createElement(Logo, null), /* @__PURE__ */ React.createElement("div", null, /* @__PURE__ */ React.createElement("small", null, "PERSONAL FINANCE"), /* @__PURE__ */ React.createElement("h1", null, "See where your ", /* @__PURE__ */ React.createElement("br", null), "money goes."), /* @__PURE__ */ React.createElement("p", null, "Track income, spending and monthly budgets in one place.")), /* @__PURE__ */ React.createElement("div", { className: "preview" }, /* @__PURE__ */ React.createElement("div", { className: "row" }, /* @__PURE__ */ React.createElement("b", null, "Monthly spending"), /* @__PURE__ */ React.createElement("small", null, "EXAMPLE")), /* @__PURE__ */ React.createElement("h2", null, "\u20B918,450 ", /* @__PURE__ */ React.createElement("span", null, "of \u20B930,000")), /* @__PURE__ */ React.createElement("div", { className: "track" }, /* @__PURE__ */ React.createElement("div", { style: { width: "61.5%" } })), /* @__PURE__ */ React.createElement("div", { className: "row" }, "\u20B911,550 left ", /* @__PURE__ */ React.createElement("span", null, "62% used")))), /* @__PURE__ */ React.createElement("section", { className: "formside" }, /* @__PURE__ */ React.createElement("form", { onSubmit: submit }, /* @__PURE__ */ React.createElement("h2", null, signup ? "Create your account" : "Welcome back"), /* @__PURE__ */ React.createElement("p", null, "Accounts and data stay on this computer."), /* @__PURE__ */ React.createElement("label", null, "Email", /* @__PURE__ */ React.createElement("input", { name: "email", type: "email", autoComplete: "email", required: true, placeholder: "you@example.com" })), /* @__PURE__ */ React.createElement("label", null, "Password", /* @__PURE__ */ React.createElement("input", { name: "password", type: "password", minLength: "8", required: true, autoComplete: signup ? "new-password" : "current-password", placeholder: "At least 8 characters" })), /* @__PURE__ */ React.createElement("p", { role: "alert" }, error), /* @__PURE__ */ React.createElement("button", { disabled: busy }, busy ? "Please wait\u2026" : signup ? "Create account" : "Sign in"), /* @__PURE__ */ React.createElement("center", null, signup ? "Already registered?" : "New to Mintline?", " ", /* @__PURE__ */ React.createElement("button", { type: "button", className: "link", onClick: () => {
    set(!signup);
    fail("");
  } }, signup ? "Sign in" : "Create account")))));
}
function Editor({ item, close, save, month, budget, busy, error }) {
  const [kind, set] = state(item.kind || "expense");
  const limit = item.limit;
  useEffect(() => {
    const d = document.querySelector("dialog");
    d.showModal();
    d.oncancel = close;
  }, []);
  function submit(e) {
    e.preventDefault();
    let data = Object.fromEntries(new FormData(e.target));
    data.amount = Math.round(Number(data.amount) * 100);
    if (limit) save("budget", "PUT", { month, amount: data.amount });
    else save(item.id ? "entries/" + item.id : "entries", item.id ? "PUT" : "POST", { ...data, kind });
  }
  return /* @__PURE__ */ React.createElement("dialog", null, /* @__PURE__ */ React.createElement("form", { onSubmit: submit }, /* @__PURE__ */ React.createElement("div", { className: "row" }, /* @__PURE__ */ React.createElement("h2", null, limit ? "Monthly budget" : item.id ? "Edit transaction" : "Add transaction"), /* @__PURE__ */ React.createElement("button", { type: "button", className: "link", onClick: close, "aria-label": "Close" }, "\u2715")), limit ? /* @__PURE__ */ React.createElement("p", null, monthName(month), " \xB7 Enter zero to remove the limit.") : /* @__PURE__ */ React.createElement(React.Fragment, null, /* @__PURE__ */ React.createElement("div", { className: "tabs" }, ["expense", "income"].map((k) => /* @__PURE__ */ React.createElement("button", { type: "button", key: k, className: kind === k ? "" : "plain", onClick: () => set(k) }, k === "expense" ? "Expense" : "Income"))), /* @__PURE__ */ React.createElement("label", null, "Description", /* @__PURE__ */ React.createElement("input", { name: "title", required: true, maxLength: "72", defaultValue: item.title, placeholder: "e.g. Groceries" }))), /* @__PURE__ */ React.createElement("label", null, "Amount (\u20B9)", /* @__PURE__ */ React.createElement("input", { name: "amount", type: "number", min: limit ? 0 : 0.01, max: "999999999.99", step: "0.01", required: true, defaultValue: limit ? budget / 100 : item.amount / 100 || "" })), !limit && /* @__PURE__ */ React.createElement(React.Fragment, null, /* @__PURE__ */ React.createElement("label", null, "Category", /* @__PURE__ */ React.createElement("select", { name: "category", key: kind, defaultValue: item.category }, categories[kind].map((c) => /* @__PURE__ */ React.createElement("option", { key: c }, c)))), /* @__PURE__ */ React.createElement("label", null, "Date", /* @__PURE__ */ React.createElement("input", { type: "date", name: "day", required: true, min: "1000-01-01", max: "9999-12-31", defaultValue: item.day || (current === month ? today : month + "-01") }))), /* @__PURE__ */ React.createElement("p", { role: "alert" }, error), /* @__PURE__ */ React.createElement("button", { disabled: busy }, limit ? "Save budget" : "Save transaction"), item.id && /* @__PURE__ */ React.createElement("button", { type: "button", disabled: busy, className: "link red", onClick: () => confirm("Delete this transaction?") && save("entries/" + item.id, "DELETE") }, "Delete transaction")));
}
function total(entries, kind) {
  return entries.reduce((sum, e) => sum + (e.kind === kind ? e.amount : 0), 0);
}
function Charts({ all, month, entries, spent }) {
  const groups = categories.expense.map((name, i) => ({ name, color: colors[i], value: total(entries.filter((e) => e.category === name || name === "Other" && !categories.expense.includes(e.category)), "expense") })).filter((g) => g.value).sort((a, b) => b.value - a.value);
  let angle = 0;
  const gradient = groups.map((g) => g.color + " " + angle + "% " + (angle += 100 * g.value / spent) + "%").join(",");
  const series = Array.from({ length: 6 }, (_, i) => {
    const m = shift(month, i - 5), rows = all.filter((e) => e.day.startsWith(m));
    return { m, income: total(rows, "income"), expense: total(rows, "expense") };
  });
  const max = Math.max(1, ...series.flatMap((s) => [s.income, s.expense]));
  return /* @__PURE__ */ React.createElement("div", { className: "charts" }, /* @__PURE__ */ React.createElement("section", null, /* @__PURE__ */ React.createElement("h3", null, "Spending by category"), /* @__PURE__ */ React.createElement("div", { className: "split" }, /* @__PURE__ */ React.createElement("div", { className: "ring", style: { background: gradient ? "conic-gradient(" + gradient + ")" : "#edf1ef" } }, /* @__PURE__ */ React.createElement("b", null, groups.length, /* @__PURE__ */ React.createElement("small", null, "Categories"))), /* @__PURE__ */ React.createElement("div", { className: "legend" }, groups.length ? groups.map((g) => /* @__PURE__ */ React.createElement("div", { key: g.name, className: "row" }, /* @__PURE__ */ React.createElement("span", null, /* @__PURE__ */ React.createElement("i", { style: { background: g.color } }), g.name), /* @__PURE__ */ React.createElement("b", null, money(g.value)))) : /* @__PURE__ */ React.createElement("p", null, "No expenses this month.")))), /* @__PURE__ */ React.createElement("section", null, /* @__PURE__ */ React.createElement("h3", null, "Cash flow"), /* @__PURE__ */ React.createElement("div", { className: "keys" }, /* @__PURE__ */ React.createElement("i", null), "Income ", /* @__PURE__ */ React.createElement("i", { className: "orange" }), "Expenses"), /* @__PURE__ */ React.createElement("div", { className: "bars" }, series.map((s) => /* @__PURE__ */ React.createElement("div", { key: s.m, title: monthName(s.m) + " \xB7 In " + money(s.income) + " \xB7 Out " + money(s.expense) }, /* @__PURE__ */ React.createElement("div", { style: { height: 100 * s.income / max + "%" } }), /* @__PURE__ */ React.createElement("div", { className: "orange", style: { height: 100 * s.expense / max + "%" } }), /* @__PURE__ */ React.createElement("span", null, monthName(s.m).slice(0, 3)))))));
}
function Dashboard({ data, reload, logout }) {
  const [month, change] = state(current), [item, edit] = state(null), [busy, wait] = state(false), [error, fail] = state(""), [query, search] = state(""), [filter, choose] = state("all");
  const entries = data.entries.filter((e) => e.day.startsWith(month));
  const income = total(entries, "income"), spent = total(entries, "expense"), budget = data.budgets[month] || 0;
  const shown = entries.filter((e) => (filter === "all" || e.kind === filter) && (e.title + " " + e.category).toLowerCase().includes(query.toLowerCase()));
  function select(m) {
    change(m);
    search("");
    choose("all");
  }
  async function run(action) {
    wait(true);
    fail("");
    try {
      await action();
      await reload();
      edit(null);
    } catch (e) {
      fail(e.message);
    } finally {
      wait(false);
    }
  }
  function save(path, method, body) {
    run(async () => {
      await api(path, method, body);
      if (body?.day) select(body.day.slice(0, 7));
    });
  }
  function sample() {
    run(async () => {
      for (const [day, title, category, amount] of [[1, "Monthly salary", "Salary", 42e3], [2, "Apartment rent", "Housing", 11500], [3, "Metro pass", "Transport", 1250], [4, "Groceries", "Food", 2420], [6, "Internet", "Bills", 780], [7, "Dinner", "Food", 950], [9, "Cinema", "Leisure", 680]])
        await api("entries", "POST", { day: month + "-0" + day, title, category, amount: amount * 100, kind: day === 1 ? "income" : "expense" });
      if (!budget) await api("budget", "PUT", { month, amount: 3e6 });
    });
  }
  return /* @__PURE__ */ React.createElement(React.Fragment, null, /* @__PURE__ */ React.createElement("header", null, /* @__PURE__ */ React.createElement("div", { className: "row wrap" }, /* @__PURE__ */ React.createElement(Logo, null), /* @__PURE__ */ React.createElement("div", { className: "tools" }, /* @__PURE__ */ React.createElement("span", null, data.email), /* @__PURE__ */ React.createElement("button", { className: "plain", onClick: () => run(logout) }, "Sign out")))), /* @__PURE__ */ React.createElement("main", { className: "wrap" }, /* @__PURE__ */ React.createElement("div", { className: "row heading" }, /* @__PURE__ */ React.createElement("h1", null, "Overview"), /* @__PURE__ */ React.createElement("div", { className: "tools" }, /* @__PURE__ */ React.createElement("div", { className: "calendar" }, /* @__PURE__ */ React.createElement("button", { "aria-label": "Previous month", disabled: month === "1000-01", onClick: () => select(shift(month, -1)) }, "\u2039"), monthName(month), /* @__PURE__ */ React.createElement("button", { "aria-label": "Next month", disabled: month === "9999-12", onClick: () => select(shift(month, 1)) }, "\u203A")), /* @__PURE__ */ React.createElement("button", { disabled: busy, onClick: () => edit({}) }, "\uFF0B Add transaction"))), !item && error && /* @__PURE__ */ React.createElement("p", { role: "alert" }, error), /* @__PURE__ */ React.createElement("div", { className: "metrics" }, /* @__PURE__ */ React.createElement("section", { className: "net" }, "Monthly balance", /* @__PURE__ */ React.createElement("h2", null, money(income - spent)), /* @__PURE__ */ React.createElement("span", null, "Income less expenses")), /* @__PURE__ */ React.createElement("section", null, "Income", /* @__PURE__ */ React.createElement("h2", null, money(income)), /* @__PURE__ */ React.createElement("span", { className: "green" }, "\u2199 Money in")), /* @__PURE__ */ React.createElement("section", null, "Expenses", /* @__PURE__ */ React.createElement("h2", null, money(spent)), /* @__PURE__ */ React.createElement("span", { className: "red" }, "\u2197 Money out")), /* @__PURE__ */ React.createElement("section", null, /* @__PURE__ */ React.createElement("div", { className: "row" }, "Budget", /* @__PURE__ */ React.createElement("button", { className: "link", onClick: () => edit({ limit: true }) }, budget ? "Edit" : "Set budget")), /* @__PURE__ */ React.createElement("h2", null, budget ? money(budget) : "No limit"), /* @__PURE__ */ React.createElement("div", { className: "track" }, /* @__PURE__ */ React.createElement("div", { style: { width: (budget ? Math.min(100, spent / budget * 100) : 0) + "%", background: spent > budget ? "#db7052" : "" } })), /* @__PURE__ */ React.createElement("span", null, budget ? money(Math.abs(budget - spent)) + (spent > budget ? " over budget" : " left") : "Set a monthly limit"))), /* @__PURE__ */ React.createElement(Charts, { ...{ month, entries, spent, all: data.entries } }), /* @__PURE__ */ React.createElement("section", null, /* @__PURE__ */ React.createElement("div", { className: "row heading" }, /* @__PURE__ */ React.createElement("h3", null, "Transactions (", shown.length, ")"), /* @__PURE__ */ React.createElement("div", { className: "tools" }, /* @__PURE__ */ React.createElement("input", { type: "search", "aria-label": "Search", placeholder: "Search transactions", value: query, onChange: (e) => search(e.target.value) }), /* @__PURE__ */ React.createElement("select", { "aria-label": "Filter", value: filter, onChange: (e) => choose(e.target.value) }, /* @__PURE__ */ React.createElement("option", { value: "all" }, "All types"), /* @__PURE__ */ React.createElement("option", { value: "income" }, "Income"), /* @__PURE__ */ React.createElement("option", { value: "expense" }, "Expenses")))), shown.map((e) => /* @__PURE__ */ React.createElement("button", { key: e.id, className: "entry", onClick: () => edit(e) }, /* @__PURE__ */ React.createElement("span", null, e.title, /* @__PURE__ */ React.createElement("small", null, e.day)), /* @__PURE__ */ React.createElement("span", null, e.category), /* @__PURE__ */ React.createElement("b", { className: e.kind === "income" ? "green" : "" }, e.kind === "income" ? "+" : "\u2212", money(e.amount)), /* @__PURE__ */ React.createElement("span", null, "\u270E"))), !shown.length && /* @__PURE__ */ React.createElement("center", null, /* @__PURE__ */ React.createElement("p", null, entries.length ? "No matching transactions." : "No transactions for this month."), !entries.length && /* @__PURE__ */ React.createElement("button", { className: "plain", disabled: busy, onClick: sample }, "Add 7 sample transactions", !budget ? " and a budget" : ""))), item && /* @__PURE__ */ React.createElement(Editor, { ...{ item, month, budget, save, busy, error, close: () => {
    if (!busy) {
      edit(null);
      fail("");
    }
  } } })));
}
function App() {
  const [data, set] = state(void 0);
  async function reload() {
    try {
      set(await api("dashboard"));
    } catch (e) {
      if (e.code === 401) set(null);
      else throw e;
    }
  }
  useEffect(() => {
    reload().catch(() => set(false));
  }, []);
  if (data === false) return /* @__PURE__ */ React.createElement("center", null, "Could not load the dashboard. ", /* @__PURE__ */ React.createElement("button", { onClick: () => location.reload() }, "Retry"));
  if (data === void 0) return /* @__PURE__ */ React.createElement("center", null, "Opening Mintline\u2026");
  return data ? /* @__PURE__ */ React.createElement(Dashboard, { ...{ data, reload, logout: () => api("logout", "POST", {}) } }) : /* @__PURE__ */ React.createElement(Login, { reload });
}
ReactDOM.createRoot(document.getElementById("root")).render(/* @__PURE__ */ React.createElement(App, null));
