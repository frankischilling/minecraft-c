import com.sun.jdi.*;
import com.sun.jdi.connect.*;
import com.sun.jdi.event.*;
import com.sun.jdi.request.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.atomic.AtomicReference;

/** Passive Code, method, field-store and exception observations only. */
public final class PulseJdi {
    final VirtualMachine vm;final PrintWriter out;final int expected;
    final List<EventRequest> requests=new ArrayList<>();final List<Object>events=new ArrayList<>();final Set<String>pinned=new HashSet<>();
    ReferenceType helper;ObjectReference world,player,stack;int active=-1,completed,sequence;long bytes;
    static final Map<String,Set<String>> SELECTED=Map.ofEntries(
        Map.entry("ob",Set.of("a(Lgs;Lfd;Liz;IIII)Z")),
        Map.entry("oi",Set.of("a(Lfd;IIILgs;)Z","a(Lfd;IIILjava/util/Random;)V","c(Lxp;IIII)Z","d(Lfd;IIII)Z","f()Z")),
        Map.entry("le",Set.of("b(Lfd;IIII)V","a(Lfd;IIIZ)V")),
        Map.entry("uu",Set.of("b(Lfd;IIII)V","f()Z")),
        Map.entry("fd",Set.of("d(IIII)V","e(IIII)Z","j(III)V","i(IIII)V","b(IIIIII)V","a(Lgs;IIIII)V","a(DDDLjava/lang/String;FF)V","c(IIIII)V","a(Z)Z","a(J)V","a(IIIIII)Z","f(II)Z","s(III)Z","r(III)Z","j(IIII)Z","k(IIII)Z")),
        Map.entry("ok",Set.of("a(II)Z")),Map.entry("lm",Set.of("b(IIII)V")),
        Map.entry("qy",Set.of("<init>(IIII)V","a(J)Lqy;")),Map.entry("ei",Set.of("a(J)V","f()J")));
    PulseJdi(VirtualMachine v,PrintWriter o,int n){vm=v;out=o;expected=n;}
    static Map<String,Object>map(Object...v){return ConstructorJson.map(v);}static void need(boolean v,String m){if(!v)throw new IllegalStateException(m);}
    static Object site(Location l){return map("class",l.declaringType().name(),"method",l.method().name(),"descriptor",l.method().signature(),"pc",l.codeIndex());}
    static boolean same(ObjectReference a,ObjectReference b){return a!=null&&b!=null&&a.uniqueID()==b.uniqueID();}
    static Field find(ObjectReference o,String owner,String name){for(Field f:o.referenceType().allFields())if(f.declaringType().name().equals(owner)&&f.name().equals(name))return f;return null;}
    Object scalar(Value v){if(v==null||v instanceof VoidValue)return null;if(v instanceof BooleanValue)return((BooleanValue)v).value();if(v instanceof ByteValue)return(int)((ByteValue)v).value();if(v instanceof ShortValue)return(int)((ShortValue)v).value();if(v instanceof IntegerValue)return((IntegerValue)v).value();
        if(v instanceof LongValue)return map("J",String.format(Locale.ROOT,"%016x",((LongValue)v).value()));if(v instanceof FloatValue)return map("F",String.format(Locale.ROOT,"%08x",Float.floatToRawIntBits(((FloatValue)v).value())));if(v instanceof DoubleValue)return map("D",String.format(Locale.ROOT,"%016x",Double.doubleToRawLongBits(((DoubleValue)v).value())));
        if(v instanceof StringReference)return((StringReference)v).value();ObjectReference o=(ObjectReference)v;Map<String,Object>r=map("class",o.referenceType().name(),"world",same(o,world),"player",same(o,player),"stack",same(o,stack));Field block=find(o,"uu","bn"),stat=find(o,"vr","e");if(block!=null)r.put("block_id",scalar(o.getValue(block)));if(stat!=null)r.put("stat_id",scalar(o.getValue(stat)));return r;}
    void emit(Object v){String line=ConstructorJson.json(v);bytes+=line.length()+1;need(bytes<=32L*1024*1024,"bounded journal");out.println(line);out.flush();need(!out.checkError(),"complete journal");}
    void event(Object v){need(events.size()<4096,"bounded active events");events.add(map("sequence",sequence++,"value",v));}
    boolean selected(Method m){return SELECTED.getOrDefault(m.declaringType().name(),Set.of()).contains(m.name()+m.signature());}
    void pin(Method m)throws Exception{String key=m.declaringType().name()+"."+m.name()+m.signature();if(!pinned.add(key))return;byte[]code=m.bytecodes();emit(map("event","code","class",m.declaringType().name(),"method",m.name(),"descriptor",m.signature(),"bytes",code.length,"sha256",HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(code))));}
    void begin(int next){if(active>=0){emit(map("event","call","call",active,"events",new ArrayList<>(events)));++completed;}active=next;events.clear();sequence=0;
        if(next>=0){List<Field>f=List.of(helper.fieldByName("world"),helper.fieldByName("player"),helper.fieldByName("stack"));Map<Field,Value>v=helper.getValues(f);world=(ObjectReference)v.get(f.get(0));player=(ObjectReference)v.get(f.get(1));stack=(ObjectReference)v.get(f.get(2));}
        for(EventRequest r:requests)r.setEnabled(next>=0);}
    void watch(ReferenceType t,String name){Field f=t.fieldByName(name);need(f!=null,"actual source field");ModificationWatchpointRequest r=vm.eventRequestManager().createModificationWatchpointRequest(f);r.setSuspendPolicy(EventRequest.SUSPEND_ALL);requests.add(r);r.setEnabled(active>=0);}
    void run()throws Exception{EventRequestManager m=vm.eventRequestManager();for(String n:new String[]{"DoorObservation","fd","iz"}){ClassPrepareRequest r=m.createClassPrepareRequest();r.addClassFilter(n);r.setSuspendPolicy(EventRequest.SUSPEND_ALL);r.enable();}
        for(String n:SELECTED.keySet()){MethodEntryRequest e=m.createMethodEntryRequest();e.addClassFilter(n);e.setSuspendPolicy(EventRequest.SUSPEND_ALL);requests.add(e);MethodExitRequest x=m.createMethodExitRequest();x.addClassFilter(n);x.setSuspendPolicy(EventRequest.SUSPEND_ALL);requests.add(x);}
        ExceptionRequest x=m.createExceptionRequest(null,true,true);x.setSuspendPolicy(EventRequest.SUSPEND_ALL);requests.add(x);boolean alive=true;
        while(alive){EventSet set=vm.eventQueue().remove(60000);need(set!=null,"source event deadline");for(Event e:set){if(e instanceof ClassPrepareEvent){ReferenceType t=((ClassPrepareEvent)e).referenceType();if(t.name().equals("DoorObservation")){helper=t;ModificationWatchpointRequest r=m.createModificationWatchpointRequest(t.fieldByName("active"));r.setSuspendPolicy(EventRequest.SUSPEND_ALL);r.enable();}else watch(t,t.name().equals("fd")?"o":"a");}
            else if(e instanceof ModificationWatchpointEvent){ModificationWatchpointEvent w=(ModificationWatchpointEvent)e;if(w.field().declaringType().name().equals("DoorObservation"))begin(((IntegerValue)w.valueToBe()).value());else if(active>=0)event(map("kind","STORE","site",site(w.location()),"receiver",scalar(w.object()),"field",w.field().declaringType().name()+"."+w.field().name(),"before",scalar(w.valueCurrent()),"value",scalar(w.valueToBe())));}
            else if(active>=0&&e instanceof MethodEntryEvent){MethodEntryEvent v=(MethodEntryEvent)e;if(!selected(v.method()))continue;pin(v.method());StackFrame f=v.thread().frame(0);List<Object>a=new ArrayList<>();for(Value arg:f.getArgumentValues())a.add(scalar(arg));event(map("kind","ENTRY","site",site(v.location()),"receiver",scalar(f.thisObject()),"arguments",a));}
            else if(active>=0&&e instanceof MethodExitEvent){MethodExitEvent v=(MethodExitEvent)e;if(selected(v.method()))event(map("kind","RETURN","site",site(v.location()),"result",scalar(v.returnValue())));}
            else if(active>=0&&e instanceof ExceptionEvent){ExceptionEvent v=(ExceptionEvent)e;List<Object>frames=new ArrayList<>();for(StackFrame f:v.thread().frames())frames.add(site(f.location()));event(map("kind","EXCEPTION","site",site(v.location()),"class",v.exception().referenceType().name().replace('.','/'),"frames",frames,"catch",v.catchLocation()==null?null:site(v.catchLocation())));}
            else if(e instanceof VMDeathEvent||e instanceof VMDisconnectEvent)alive=false;
        }try{set.resume();}catch(VMDisconnectedException ended){alive=false;}}
        need(completed==expected&&active==-1,"complete passive calls");}
    static Thread drain(InputStream in,Path p,Process target,AtomicReference<Throwable>failure){return new Thread(()->{try(OutputStream o=Files.newOutputStream(p)){long n=0;byte[]b=new byte[8192];for(int k;(k=in.read(b))>=0;){n+=k;need(n<=16L*1024*1024,"bounded source stream");o.write(b,0,k);}}catch(Throwable t){failure.compareAndSet(null,t);target.destroyForcibly();}});}
    public static void main(String[]args)throws Exception{need(args.length==10,"jdk classpath jar work profiles classes output mode main count");Path out=Path.of(args[6]);LaunchingConnector c=Bootstrap.virtualMachineManager().defaultConnector();Map<String,Connector.Argument>o=c.defaultArguments();String q="\"";o.get("home").setValue(args[0]);o.get("main").setValue(args[8]+" "+q+args[2]+q+" "+q+args[3]+q+" "+q+args[4]+q+" "+q+args[5]+q);
        o.get("options").setValue((args[7].equals("interpreter")?"-Xint ":"")+"-Xverify:all -Xmx512m -Djava.awt.headless=true -Djava.security.manager=allow --add-opens=java.base/java.util=ALL-UNNAMED --add-opens=java.base/java.lang=ALL-UNNAMED -classpath "+q+args[1]+q);o.get("suspend").setValue("true");VirtualMachine vm=c.launch(o);Process p=vm.process();AtomicReference<Throwable>failure=new AtomicReference<>();Thread a=drain(p.getInputStream(),out.resolve("target.stdout"),p,failure),b=drain(p.getErrorStream(),out.resolve("target.stderr"),p,failure);a.start();b.start();boolean done=false;
        try(PrintWriter w=new PrintWriter(Files.newBufferedWriter(out.resolve("journal.jsonl"),StandardCharsets.UTF_8))){new PulseJdi(vm,w,Integer.parseInt(args[9])).run();done=true;}finally{if(!done){try{vm.exit(1);}catch(VMDisconnectedException ignored){}p.destroyForcibly();}else try{vm.dispose();}catch(VMDisconnectedException ignored){}}
        p.waitFor();a.join(5000);b.join(5000);need(!a.isAlive()&&!b.isAlive()&&failure.get()==null&&p.exitValue()==0,"complete target and drains");System.out.println("Read-only original Iron Door pulse: "+args[9]+" calls");}
}
