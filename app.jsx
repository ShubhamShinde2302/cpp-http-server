const {useState: state,useEffect}=React
const today=new Date(Date.now()-new Date().getTimezoneOffset()*60000).toISOString().slice(0,10)
const current=today.slice(0,7)
const money=n=>(n/100).toLocaleString('en-IN',{style:'currency',currency:'INR',minimumFractionDigits:n%100?2:0})
const categories={expense:['Food','Housing','Transport','Shopping','Bills','Health','Leisure','Education','Other'],income:['Salary','Freelance','Interest','Gift','Other']}
const colors=['#187963','#f9ad66','#8486de','#ed7e79','#9fc956','#55aacc','#e2c451','#ac85b7','#94a3b8']
function shift(month,n){
  const d=new Date(month+'-01T12:00Z')
  d.setUTCMonth(d.getUTCMonth()+n)
  return d.toISOString().slice(0,7)
}
const monthName=m=>new Date(m+'-01T12:00Z').toLocaleString('en-IN',{month:'long',year:'numeric'})
async function api(path,method='GET',body){
  const res=await fetch('/api/'+path,{method,headers:{'Content-Type':'application/json'},body:JSON.stringify(body)})
  const data=await res.json()
  if(!res.ok)throw Object.assign(new Error(data.error),{code:res.status})
  return data
}
function Logo(){return <strong className="logo"><i>◩</i> Mintline</strong>}
function Login({reload}){
  const [signup,set]=state(true),[error,fail]=state(''),[busy,wait]=state(false)
  async function submit(e){
    e.preventDefault()
    wait(true);fail('')
    try{
      await api(signup?'register':'login','POST',Object.fromEntries(new FormData(e.target)))
      await reload()
    }catch(e){fail(e.message)}finally{wait(false)}
  }
  return <main className="login">
    <section className="intro"><Logo/><div><small>PERSONAL FINANCE</small><h1>See where your <br/>money goes.</h1>
    <p>Track income, spending and monthly budgets in one place.</p></div>
    <div className="preview"><div className="row"><b>Monthly spending</b><small>EXAMPLE</small></div>
    <h2>₹18,450 <span>of ₹30,000</span></h2><div className="track"><div style={{width:'61.5%'}}/></div>
    <div className="row">₹11,550 left <span>62% used</span></div></div></section>
    <section className="formside"><form onSubmit={submit}><h2>{signup?'Create your account':'Welcome back'}</h2><p>Accounts and data stay on this computer.</p>
    <label>Email<input name="email" type="email" autoComplete="email" required placeholder="you@example.com"/></label>
    <label>Password<input name="password" type="password" minLength="8" required autoComplete={signup?'new-password':'current-password'} placeholder="At least 8 characters"/></label>
    <p role="alert">{error}</p><button disabled={busy}>{busy?'Please wait…':signup?'Create account':'Sign in'}</button>
    <center>{signup?'Already registered?':'New to Mintline?'} <button type="button" className="link" onClick={()=>{set(!signup);fail('')}}>{signup?'Sign in':'Create account'}</button></center>
    </form></section></main>
}
function Editor({item,close,save,month,budget,busy,error}){
  const [kind,set]=state(item.kind||'expense')
  const limit=item.limit
  useEffect(()=>{const d=document.querySelector('dialog');d.showModal();d.oncancel=close},[])
  function submit(e){
    e.preventDefault()
    let data=Object.fromEntries(new FormData(e.target))
    data.amount=Math.round(Number(data.amount)*100)
    if(limit)save('budget','PUT',{month,amount:data.amount})
    else save(item.id?'entries/'+item.id:'entries',item.id?'PUT':'POST',{...data,kind})
  }
  return <dialog><form onSubmit={submit}>
    <div className="row"><h2>{limit?'Monthly budget':item.id?'Edit transaction':'Add transaction'}</h2><button type="button" className="link" onClick={close} aria-label="Close">✕</button></div>
    {limit?<p>{monthName(month)} · Enter zero to remove the limit.</p>:<>
    <div className="tabs">{['expense','income'].map(k=><button type="button" key={k} className={kind===k?'':'plain'} onClick={()=>set(k)}>{k==='expense'?'Expense':'Income'}</button>)}</div>
    <label>Description<input name="title" required maxLength="72" defaultValue={item.title} placeholder="e.g. Groceries"/></label></>}
    <label>Amount (₹)<input name="amount" type="number" min={limit?0:0.01} max="999999999.99" step="0.01" required defaultValue={limit?budget/100:item.amount/100||''}/></label>
    {!limit&&<><label>Category<select name="category" key={kind} defaultValue={item.category}>{categories[kind].map(c=><option key={c}>{c}</option>)}</select></label>
    <label>Date<input type="date" name="day" required min="1000-01-01" max="9999-12-31" defaultValue={item.day||(current===month?today:month+'-01')}/></label></>}
    <p role="alert">{error}</p><button disabled={busy}>{limit?'Save budget':'Save transaction'}</button>
    {item.id&&<button type="button" disabled={busy} className="link red" onClick={()=>confirm('Delete this transaction?')&&save('entries/'+item.id,'DELETE')}>Delete transaction</button>}
  </form></dialog>
}
function total(entries,kind){return entries.reduce((sum,e)=>sum+(e.kind===kind?e.amount:0),0)}
function Charts({all,month,entries,spent}){
  const groups=categories.expense.map((name,i)=>({name,color:colors[i],value:total(entries.filter(e=>e.category===name||(name==='Other'&&!categories.expense.includes(e.category))),'expense')})).filter(g=>g.value).sort((a,b)=>b.value-a.value)
  let angle=0
  const gradient=groups.map(g=>g.color+' '+angle+'% '+(angle+=100*g.value/spent)+'%').join(',')
  const series=Array.from({length:6},(_,i)=>{
    const m=shift(month,i-5),rows=all.filter(e=>e.day.startsWith(m))
    return {m,income:total(rows,'income'),expense:total(rows,'expense')}
  })
  const max=Math.max(1,...series.flatMap(s=>[s.income,s.expense]))
  return <div className="charts"><section><h3>Spending by category</h3><div className="split">
    <div className="ring" style={{background:gradient?'conic-gradient('+gradient+')':'#edf1ef'}}><b>{groups.length}<small>Categories</small></b></div>
    <div className="legend">{groups.length?groups.map(g=><div key={g.name} className="row"><span><i style={{background:g.color}}/>{g.name}</span><b>{money(g.value)}</b></div>):<p>No expenses this month.</p>}</div></div></section>
    <section><h3>Cash flow</h3><div className="keys"><i/>Income <i className="orange"/>Expenses</div>
    <div className="bars">{series.map(s=><div key={s.m} title={monthName(s.m)+' · In '+money(s.income)+' · Out '+money(s.expense)}>
    <div style={{height:100*s.income/max+'%'}}/><div className="orange" style={{height:100*s.expense/max+'%'}}/><span>{monthName(s.m).slice(0,3)}</span></div>)}</div></section></div>
}
function Dashboard({data,reload,logout}){
  const [month,change]=state(current),[item,edit]=state(null),[busy,wait]=state(false),[error,fail]=state(''),[query,search]=state(''),[filter,choose]=state('all')
  const entries=data.entries.filter(e=>e.day.startsWith(month))
  const income=total(entries,'income'),spent=total(entries,'expense'),budget=data.budgets[month]||0
  const shown=entries.filter(e=>(filter==='all'||e.kind===filter)&&(e.title+' '+e.category).toLowerCase().includes(query.toLowerCase()))
  function select(m){change(m);search('');choose('all')}
  async function run(action){
    wait(true);fail('')
    try{await action();await reload();edit(null)}catch(e){fail(e.message)}finally{wait(false)}
  }
  function save(path,method,body){run(async()=>{await api(path,method,body);if(body?.day)select(body.day.slice(0,7))})}
  function sample(){run(async()=>{
    for(const [day,title,category,amount] of [[1,'Monthly salary','Salary',42000],[2,'Apartment rent','Housing',11500],[3,'Metro pass','Transport',1250],[4,'Groceries','Food',2420],[6,'Internet','Bills',780],[7,'Dinner','Food',950],[9,'Cinema','Leisure',680]])
      await api('entries','POST',{day:month+'-0'+day,title,category,amount:amount*100,kind:day===1?'income':'expense'})
    if(!budget)await api('budget','PUT',{month,amount:3000000})
  })}
  return <><header><div className="row wrap"><Logo/><div className="tools"><span>{data.email}</span><button className="plain" onClick={()=>run(logout)}>Sign out</button></div></div></header>
  <main className="wrap"><div className="row heading"><h1>Overview</h1><div className="tools">
    <div className="calendar"><button aria-label="Previous month" disabled={month==='1000-01'} onClick={()=>select(shift(month,-1))}>‹</button>{monthName(month)}<button aria-label="Next month" disabled={month==='9999-12'} onClick={()=>select(shift(month,1))}>›</button></div>
    <button disabled={busy} onClick={()=>edit({})}>＋ Add transaction</button></div></div>
    {!item&&error&&<p role="alert">{error}</p>}
    <div className="metrics"><section className="net">Monthly balance<h2>{money(income-spent)}</h2><span>Income less expenses</span></section>
    <section>Income<h2>{money(income)}</h2><span className="green">↙ Money in</span></section>
    <section>Expenses<h2>{money(spent)}</h2><span className="red">↗ Money out</span></section>
    <section><div className="row">Budget<button className="link" onClick={()=>edit({limit:true})}>{budget?'Edit':'Set budget'}</button></div>
    <h2>{budget?money(budget):'No limit'}</h2><div className="track"><div style={{width:(budget?Math.min(100,spent/budget*100):0)+'%',background:spent>budget?'#db7052':''}}/></div>
    <span>{budget?money(Math.abs(budget-spent))+(spent>budget?' over budget':' left'):'Set a monthly limit'}</span></section></div>
    <Charts {...{month,entries,spent,all:data.entries}}/>
    <section><div className="row heading"><h3>Transactions ({shown.length})</h3><div className="tools"><input type="search" aria-label="Search" placeholder="Search transactions" value={query} onChange={e=>search(e.target.value)}/><select aria-label="Filter" value={filter} onChange={e=>choose(e.target.value)}><option value="all">All types</option><option value="income">Income</option><option value="expense">Expenses</option></select></div></div>
    {shown.map(e=><button key={e.id} className="entry" onClick={()=>edit(e)}><span>{e.title}<small>{e.day}</small></span><span>{e.category}</span><b className={e.kind==='income'?'green':''}>{e.kind==='income'?'+':'−'}{money(e.amount)}</b><span>✎</span></button>)}
    {!shown.length&&<center><p>{entries.length?'No matching transactions.':'No transactions for this month.'}</p>{!entries.length&&<button className="plain" disabled={busy} onClick={sample}>Add 7 sample transactions{!budget?' and a budget':''}</button>}</center>}</section>
    {item&&<Editor {...{item,month,budget,save,busy,error,close:()=>{if(!busy){edit(null);fail('')}}}}/>}
  </main></>
}
function App(){
  const [data,set]=state(undefined)
  async function reload(){try{set(await api('dashboard'))}catch(e){if(e.code===401)set(null);else throw e}}
  useEffect(()=>{reload().catch(()=>set(false))},[])
  if(data===false)return <center>Could not load the dashboard. <button onClick={()=>location.reload()}>Retry</button></center>
  if(data===undefined)return <center>Opening Mintline…</center>
  return data?<Dashboard {...{data,reload,logout:()=>api('logout','POST',{})}}/>:<Login reload={reload}/>
}
ReactDOM.createRoot(document.getElementById('root')).render(<App/>)
