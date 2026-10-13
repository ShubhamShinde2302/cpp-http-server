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
function Dashboard({ data, logout }) {
  return /* @__PURE__ */ React.createElement("main", { className: "wrap" }, /* @__PURE__ */ React.createElement(Logo, null), /* @__PURE__ */ React.createElement("p", null, "Signed in as ", data.email), /* @__PURE__ */ React.createElement("button", { onClick: logout }, "Sign out"));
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
  return data ? /* @__PURE__ */ React.createElement(Dashboard, { ...{ data, reload, logout: async () => {
    await api("logout", "POST", {});
    await reload();
  } } }) : /* @__PURE__ */ React.createElement(Login, { reload });
}
ReactDOM.createRoot(document.getElementById("root")).render(/* @__PURE__ */ React.createElement(App, null));
