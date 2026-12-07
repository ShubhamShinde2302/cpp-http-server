"""Run with Python 3 after building. Uses a temporary database."""
import os, shutil, json, tempfile, subprocess, time, http.client, socket
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

root = Path(__file__).resolve().parent
with socket.socket() as s:
    s.bind(('127.0.0.1',0))
    port=s.getsockname()[1]

def api(method,path,data=None,cookie='',status=200):
    conn=http.client.HTTPConnection('127.0.0.1',port,timeout=15)
    conn.request(method,'/api/'+path,json.dumps(data or {}),{'Content-Type':'application/json','Cookie':cookie})
    response=conn.getresponse()
    body=response.read()
    assert response.status==status,(path,response.status,body)
    return json.loads(body),response.getheader('Set-Cookie','').split(';')[0]

def launch(folder):
    proc=subprocess.Popen([root/('Ledger.exe' if os.name=='nt' else 'Ledger'),str(port)],cwd=folder)
    time.sleep(1)
    for _ in range(5):
        try:
            api('GET','health')
            return proc
        except ConnectionError:
            time.sleep(.1)
    proc.terminate()
    proc.wait()
    raise RuntimeError('Startup failed')

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as folder:
        shutil.copytree(root/'public',Path(folder)/'public')
        proc=launch(folder)
        try:
            for path, expected in [('/hello',b'Welcome'),('/about',b'C++'),('/',b'Mintline'),('/app.js',b'Dashboard')]:
                conn=http.client.HTTPConnection('127.0.0.1',port,timeout=5)
                conn.request('GET',path)
                response=conn.getresponse()
                assert response.status==200 and expected in response.read()
                conn.close()
            creds=dict(email='a@example.com',password='testpass123')
            api('GET','dashboard',status=401)
            _,a=api('POST','register',creds,status=201)
            api('POST','register',creds,status=409)
            _,b=api('POST','register',dict(creds,email='b@example.com'),status=201)
            entry=dict(day='2026-12-12',kind='expense',category='Food',title="Café's lunch",amount=35050)
            api('POST','entries',dict(entry,day='2026-02-30'),a,400)
            api('POST','entries',dict(entry,amount=-5),a,400)
            api('POST','entries',dict(entry,category='Travel'),a,400)
            api('POST','entries',dict(entry,amount=1.5),a,400)
            assert api('GET','session',None,a)[0]['email']==creds['email']
            item=api('POST','entries',entry,a,201)[0]
            url='entries/'+str(item['id'])
            api('GET','session',None,'sid=invalid',401)
            api('PUT',url,entry,b,404)
            api('DELETE',url,None,b,404)
            api('PUT',url,dict(entry,amount=45000),a)
            api('PUT','budget',dict(month='2026-12',amount=100000),a)
            other = api('GET','dashboard',None,b)[0]
            assert other['entries'] == [] and other['budgets'] == {}
            with ThreadPoolExecutor(6) as pool:
                list(pool.map(lambda _:api('POST','entries',entry,b,201),range(12)))
            assert len(api('GET','dashboard',None,b)[0]['entries'])==12
            api('POST','logout',None,a)
            api('GET','dashboard',None,a,401)
            proc.terminate()
            proc.wait()
            with socket.socket() as s:
                s.bind(("127.0.0.1",0))
                port=s.getsockname()[1]
            proc=launch(folder)
            api('POST','login',dict(creds,password='incorrect'),status=401)
            _,a=api('POST','login',creds)
            data=api('GET','dashboard',None,a)[0]
            assert data['entries']==[dict(entry,**item,amount=45000)] and data['budgets']=={'2026-12':100000},data
            api('DELETE',url,None,a)
            assert api('GET','dashboard',None,a)[0]['entries']==[]
            print('All API tests passed')
        finally:
            proc.terminate()
            proc.wait()
