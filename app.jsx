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
function Dashboard({data,logout}){
  return <main className="wrap"><Logo/><p>Signed in as {data.email}</p><button onClick={logout}>Sign out</button></main>
}
function App(){
  const [data,set]=state(undefined)
  async function reload(){try{set(await api('dashboard'))}catch(e){if(e.code===401)set(null);else throw e}}
  useEffect(()=>{reload().catch(()=>set(false))},[])
  if(data===false)return <center>Could not load the dashboard. <button onClick={()=>location.reload()}>Retry</button></center>
  if(data===undefined)return <center>Opening Mintline…</center>
  return data?<Dashboard {...{data,reload,logout:async()=>{await api('logout','POST',{});await reload()}}}/>:<Login reload={reload}/>
}
ReactDOM.createRoot(document.getElementById('root')).render(<App/>)
