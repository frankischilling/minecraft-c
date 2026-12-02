import java.io.*;
import java.lang.reflect.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import java.util.concurrent.atomic.AtomicLong;

/** Prepared operands for the unchanged original UW contact method. */
public final class SlimeContactObservation {
    static kq app;
    static xi writer;
    static fd world;
    static lm chunk;
    static dc player;
    static uw slime;
    static Random shared;
    static Path archive, directory;
    static int network, nativeLinks, rejectedWrites, execs, mode;
    static final List<Object> sounds=new ArrayList<>();

    static void need(boolean ok,String message) { if(!ok) throw new AssertionError(message); }
    static Field field(Class<?> owner,String name) throws Exception { Field f=owner.getDeclaredField(name); f.setAccessible(true); return f; }
    static Object get(Object value,Class<?> owner,String name) throws Exception { return field(owner,name).get(value); }
    static void put(Object value,Class<?> owner,String name,Object replacement) throws Exception { field(owner,name).set(value,replacement); }
    static Map<String,Object> map(Object... values) { return ConstructorJson.map(values); }
    static String f(float value) { return String.format(Locale.ROOT,"%08x",Float.floatToRawIntBits(value)); }
    static String d(double value) { return String.format(Locale.ROOT,"%016x",Double.doubleToRawLongBits(value)); }
    static String hash(byte[] value) throws Exception { return HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(value)); }
    static Object random(Random value) throws Exception {
        return value==null?null:List.of(String.format(Locale.ROOT,"%016x",((AtomicLong)get(value,Random.class,"seed")).get()),
            get(value,Random.class,"haveNextNextGaussian"),d((Double)get(value,Random.class,"nextNextGaussian")));
    }
    static Object entity(sn value) throws Exception {
        return map("position",List.of(d(value.aM),d(value.aN),d(value.aO)),"motion",List.of(d(value.aP),d(value.aQ),d(value.aR)),
            "bounds",List.of(d(value.aW.a),d(value.aW.b),d(value.aW.c),d(value.aW.d),d(value.aW.e),d(value.aW.f)),
            "world_same",value.aI==world,"removed",value.be,"attacked",value.bb,"random",random(value.bs));
    }
    static Object stats(String name) throws Exception {
        TreeMap<Integer,Integer> ordered=new TreeMap<>();
        for(Map.Entry<?,?> item:((Map<?,?>)get(writer,xi.class,name)).entrySet())
            need(ordered.put((Integer)get(item.getKey(),vr.class,"e"),((Number)item.getValue()).intValue())==null,"unique statistics");
        List<Object> result=new ArrayList<>(); for(Map.Entry<Integer,Integer> item:ordered.entrySet()) result.add(List.of(item.getKey(),item.getValue())); return result;
    }
    static Object state() throws Exception {
        return map("slime",entity(slime),"size",slime.v(),"player",entity(player),
            "health",player.Y,"previous_health",player.Z,"hurt_resistance",player.by,"hurt_time",player.aa,"hurt_maximum",player.ab,
            "previous_damage",get(player,ls.class,"au"),"idle",get(player,ls.class,"av"),"armor_remainder",get(player,gs.class,"bO"),
            "damage_animation",f(player.ac),"damage_yaw",f(player.ad),"limb",f(player.al),"world_random",random(world.r),"math_random",random(shared),
            "world_counts",List.of(world.b.size(),world.d.size()),"remote",world.B,"difficulty",world.q,
            "statistics",map("total",stats("a"),"unsent",stats("b"),"dirty",get(writer,xi.class,"c")),"sounds",new ArrayList<>(sounds));
    }
    static void setup(String[] input) throws Exception {
        mode=Integer.parseInt(input[4]);
        world=new fd(new wy(),"SlimeContactReference",xa.a(0),5143L); world.a(new br(8,64,8));
        chunk=world.c(0,0); need(chunk.getClass()==lm.class && world.w().getClass()==ok.class,"canonical Chunk and provider");
        Arrays.fill(chunk.b,(byte)0); Arrays.fill(chunk.e.a,(byte)0); Arrays.fill(chunk.f.a,(byte)0); Arrays.fill(chunk.g.a,(byte)0); Arrays.fill(chunk.h,(byte)64);
        for(int x=0;x<16;++x) for(int z=0;z<16;++z) chunk.b[(x*16+z)*128+63]=2;
        player=new dc(app,world,app.k,0); app.f=world; app.h=player; app.i=player;
        slime=new uw(world); slime.e(Integer.parseInt(input[1])); slime.e(8.5,65.5,8.5);
        player.e(8.5+Double.parseDouble(input[2]),65.5,8.5+Double.parseDouble(input[3]));
        need(world.b(player) && world.b(slime),"actual published entities");
        player.Y=20; player.Z=17; player.by=0; player.aa=3; player.ab=4; player.ac=99; player.ad=0; player.al=.25f; player.bb=false;
        put(player,ls.class,"au",0); put(player,ls.class,"av",17); put(player,ls.class,"ah",false); put(player,gs.class,"bO",0);
        player.aP=.25; player.aQ=-.375; player.aR=.125;
        player.bs.setSeed(38); slime.bs.setSeed(73); world.r.setSeed(2468); shared.setSeed(0);
        ((Map<?,?>)get(writer,xi.class,"a")).clear(); ((Map<?,?>)get(writer,xi.class,"b")).clear(); put(writer,xi.class,"c",false);
        sounds.clear(); world.q=2;
        if(mode==1) for(int z=0;z<16;++z) for(int y=64;y<70;++y) chunk.b[(9*16+z)*128+y]=1;
        if(mode==2 || mode==3) { player.by=20; put(player,ls.class,"au",2); }
        if(mode==4) player.Y=0;
        if(mode==5) world.B=true;
        if(mode==6) world.q=0;
        if(mode==7) world.q=3;
        if(mode==8) slime.bs=null;
        if(mode==10 || mode==15) slime.aI=null;
        if(mode==12) player.aI=null;
        if(mode==13) player.bs=null;
        world.a(new Observer());
    }
    static final class Observer implements pm {
        public void a(String name,double x,double y,double z,float volume,float pitch) {
            sounds.add(map("name",name,"position",List.of(d(x),d(y),d(z)),"volume",f(volume),"pitch",f(pitch)));
            if(mode==9 && name.equals("mob.slimeattack")) throw new IllegalStateException("authored sound observer failure");
            if(mode==16 && name.equals("random.hurt")) slime.aI=null;
            if(mode==17 && name.equals("random.hurt")) throw new IllegalStateException("authored Player sound observer failure");
        }
        public void a(sn value) { throw new AssertionError("unexpected publication"); }
        public void b(sn value) { throw new AssertionError("unexpected removal"); }
        public void a(String n,double x,double y,double z,double a,double b,double c) { throw new AssertionError("unexpected particle"); }
        public void a(int x,int y,int z) {}
        public void b(int x,int y,int z,int a,int b,int c) {}
        public void e() { throw new AssertionError("unexpected refresh"); }
        public void a(String n,int x,int y,int z) { throw new AssertionError("unexpected record"); }
        public void a(int x,int y,int z,ow value) { throw new AssertionError("unexpected TileEntity"); }
        public void a(gs p,int a,int b,int c,int d,int e) { throw new AssertionError("unexpected event"); }
    }
    static void workers() throws Exception {
        long deadline=System.nanoTime()+10_000_000_000L;
        for(;;) {
            boolean found=false;
            for(Thread t:Thread.getAllStackTraces().keySet()) if(t.getClass().getName().equals("vk")||t.getClass().getName().equals("vj")) { found=true; t.join(100); }
            if(!found && !(Boolean)get(get(writer,xi.class,"d"),cj.class,"a")) return;
            need(System.nanoTime()<deadline,"statistics workers deadline"); Thread.sleep(1);
        }
    }
    @SuppressWarnings("removal") static final class Guard extends SecurityManager {
        public void checkPermission(Permission permission) {}
        public void checkConnect(String host,int port) { ++network; throw new SecurityException("network"); }
        public void checkListen(int port) { ++network; throw new SecurityException("listen"); }
        public void checkLink(String name) { ++nativeLinks; throw new SecurityException("native link"); }
        public void checkExec(String command) { ++execs; throw new SecurityException("exec"); }
        public void checkWrite(String path) { if(!Path.of(path).toAbsolutePath().normalize().startsWith(directory)) { ++rejectedWrites; throw new SecurityException("outside isolated directory"); } }
        public void checkDelete(String path) { checkWrite(path); }
    }
    static void bind(Path names) throws Exception {
        for(String name:Files.readAllLines(names,StandardCharsets.US_ASCII)) {
            Class<?> type=Class.forName(name.replace('/','.'),false,SlimeContactObservation.class.getClassLoader());
            need(Path.of(type.getProtectionDomain().getCodeSource().getLocation().toURI()).toRealPath().equals(archive),"unchanged game class origin "+name);
            byte[] bytes; try(InputStream in=type.getResourceAsStream("/"+name+".class")) { need(in!=null,"class resource"); bytes=in.readAllBytes(); }
            System.out.println("CLASS "+name+" "+bytes.length+" "+hash(bytes));
        }
    }
    @SuppressWarnings("removal") public static void main(String[] args) throws Exception {
        need(args.length==4,"archive isolated-directory profiles class-names"); archive=Path.of(args[0]).toRealPath(); directory=Path.of(args[1]).toRealPath();
        System.setSecurityManager(new Guard()); bind(Path.of(args[3])); app=new kq(null,null,null,854,480,false,null);
        try {
            app.k=new gr("SlimeContactComponent","-"); put(app,net.minecraft.client.Minecraft.class,"Z",directory.toFile());
            writer=new xi(app.k,directory.toFile()); app.I=writer; ep.f.a(new kh(app)); workers();
            shared=(Random)get(null,Class.forName("java.lang.Math$RandomNumberGeneratorHolder"),"randomNumberGenerator");
            int count=0;
            for(String line:Files.readAllLines(Path.of(args[2]),StandardCharsets.US_ASCII)) {
                String[] input=line.split(" "); need(input.length==6 && Integer.parseInt(input[0])==count,"ordered profile"); setup(input);
                for(int step=0;step<Integer.parseInt(input[5]);++step) {
                    Object before=state(); String exception="NONE"; List<String> frames=new ArrayList<>();
                    try { slime.b(mode==11||mode==15?null:player); }
                    catch(NullPointerException|IllegalStateException failure) {
                        exception=failure.getClass().getName().replace('.','/');
                        for(StackTraceElement frame:failure.getStackTrace()) {
                            if(frame.getClassName().equals("SlimeContactObservation") && frame.getMethodName().equals("main")) break;
                            frames.add(frame.getClassName()+"."+frame.getMethodName());
                        }
                    }
                    System.out.println("SLIME_CONTACT "+ConstructorJson.json(map("schema","SLIME_CONTACT_ROW_V1","case",count,"step",step,"input",Arrays.asList(input),
                        "result",null,"exception",exception,"exception_frames",frames,"before",before,"after",state())));
                }
                ++count; player=null; slime=null; world=null; chunk=null; if(count%4==0) System.gc();
            }
            need(network==0 && nativeLinks==0 && rejectedWrites==0 && execs==0,"external effect guards");
            System.out.println("SLIME_CONTACT_COMPLETE cases="+count+" network=0 native=0 rejected_writes=0 exec=0 ticks=0 GUI=0");
        } finally {
            if(writer!=null) workers(); app.J=false;
            for(Thread thread:Thread.getAllStackTraces().keySet()) if(thread.getName().equals("Timer hack thread")) { thread.interrupt(); thread.join(2000); need(!thread.isAlive(),"Timer worker retirement"); }
        }
    }
}
