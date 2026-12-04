import java.io.*;
import java.lang.reflect.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import java.util.concurrent.atomic.AtomicLong;

/** Prepared operands; every game constructor, setter, predicate and hook is original. */
public final class DoorObservation {
    static volatile int active=-1;
    static kq app; static xi writer; static fd world; static lm chunk; static dc player;
    static ix inventory; static iz stack; static Random itemRandom,shared;
    static Path archive,directory; static int network,nativeLinks,rejectedWrites,execs,lowerY,fault;
    static List<?> light; static final List<Object> events=new ArrayList<>();
    static void need(boolean v,String m){if(!v)throw new AssertionError(m);}
    static Field field(Class<?> c,String n)throws Exception{Field f=c.getDeclaredField(n);f.setAccessible(true);return f;}
    static Object get(Object o,Class<?> c,String n)throws Exception{return field(c,n).get(o);}
    static void put(Object o,Class<?> c,String n,Object v)throws Exception{field(c,n).set(o,v);}
    static Map<String,Object> map(Object...v){return ConstructorJson.map(v);}
    static String d(double v){return String.format(Locale.ROOT,"%016x",Double.doubleToRawLongBits(v));}
    static Object random(Random r)throws Exception{return List.of(String.format(Locale.ROOT,"%016x",((AtomicLong)get(r,Random.class,"seed")).get()),get(r,Random.class,"haveNextNextGaussian"),d((Double)get(r,Random.class,"nextNextGaussian")));}
    static String fnv(byte[] bytes){long h=0xcbf29ce484222325L;for(byte b:bytes)h=(h^(b&255))*0x100000001b3L;return String.format(Locale.ROOT,"%016x",h);}
    static String sha(byte[] bytes)throws Exception{return HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(bytes));}
    static Object planes(boolean full)throws Exception{return map("blocks",full?sha(chunk.b):fnv(chunk.b),"metadata",full?sha(chunk.e.a):fnv(chunk.e.a),"skylight",full?sha(chunk.f.a):fnv(chunk.f.a),"block_light",full?sha(chunk.g.a):fnv(chunk.g.a),"heightmap",full?sha(chunk.h):fnv(chunk.h));}
    static int index(int x,int y,int z){return ((x&15)<<11)|((z&15)<<7)|y;}
    static int id(int x,int y,int z){return y<0||y>=128?0:chunk.b[index(x,y,z)]&255;}
    static int meta(int x,int y,int z){if(y<0||y>=128)return 0;int i=index(x,y,z);return(chunk.e.a[i>>1]>>((i&1)*4))&15;}
    static void cell(int x,int y,int z,int id,int data){if(y<0||y>=128)return;int i=index(x,y,z),s=(i&1)*4;chunk.b[i]=(byte)id;chunk.e.a[i>>1]=(byte)((chunk.e.a[i>>1]&~(15<<s))|((data&15)<<s));}
    static List<Object> cells(){List<Object> a=new ArrayList<>();for(int x=7;x<=9;++x)for(int z=7;z<=9;++z)for(int y=lowerY-1;y<=lowerY+1;++y)a.add(List.of(x,y,z,id(x,y,z),meta(x,y,z)));return a;}
    static Object stack()throws Exception{return map("id",stack.c,"count",stack.a,"animation",stack.b,"damage",get(stack,iz.class,"d"));}
    static Object stats(String n)throws Exception{TreeMap<Integer,Integer> m=new TreeMap<>();for(Map.Entry<?,?> e:((Map<?,?>)get(writer,xi.class,n)).entrySet())need(m.put((Integer)get(e.getKey(),vr.class,"e"),((Number)e.getValue()).intValue())==null,"unique stats");List<Object>a=new ArrayList<>();for(Map.Entry<Integer,Integer>e:m.entrySet())a.add(List.of(e.getKey(),e.getValue()));return a;}
    static int used(int id)throws Exception{Object v=((Map<?,?>)get(writer,xi.class,"a")).get(jl.E[id]);return v==null?0:((Number)v).intValue();}
    static Object lights(){List<Object>a=new ArrayList<>();for(Object o:light){st r=(st)o;a.add(List.of(r.a==eb.a?"sky":"block",r.b,r.c,r.d,r.e,r.f,r.g));}return a;}
    static Object state()throws Exception{return map("cells",cells(),"planes",planes(false),"editing",world.o,"remote",world.B,"stack",stack(),"inventory_same",player.c==inventory,"slot_same",inventory.a[0]==stack,
        "world_random",random(world.r),"player_random",random(player.bs),"item_random",random(itemRandom),"statistics",map("used_wood",used(324),"used_iron",used(330)),"events",new ArrayList<>(events),
        "plane_sha256",planes(true),"statistics_raw",map("total",stats("a"),"unsent",stats("b"),"dirty",get(writer,xi.class,"c")),"light_queue",lights(),"world_entities",world.b.size(),"world_players",world.d.size(),"chunk_modified",chunk.o);}
    static List<Object> tail(){return List.of(id(8,lowerY,8),meta(8,lowerY,8),id(8,lowerY+1,8),meta(8,lowerY+1,8),world.o,stack.a);}
    static final class Observer implements pm {
        public void a(int x,int y,int z){List<Object> e=new ArrayList<>(List.of("cell",x,y,z));e.addAll(tail());events.add(e);if(x==8&&z==8&&(fault==4&&y==lowerY||fault==5&&y==lowerY+1))throw new IllegalStateException("authored Door cell observer failure");}
        public void b(int x,int y,int z,int a,int b,int c){List<Object> e=new ArrayList<>(List.of("range",x,y,z,a,b,c));e.addAll(tail());events.add(e);}
        public void a(String n,double x,double y,double z,float v,float p){events.add(List.of("sound",n,d(x),d(y),d(z),String.format(Locale.ROOT,"%08x",Float.floatToRawIntBits(v)),String.format(Locale.ROOT,"%08x",Float.floatToRawIntBits(p))));}
        public void a(sn e){events.add(List.of("add",e.getClass().getName()));}public void b(sn e){events.add(List.of("remove",e.getClass().getName()));}
        public void a(String n,double x,double y,double z,double a,double b,double c){events.add(List.of("particle",n));}
        public void e(){events.add(List.of("refresh"));}public void a(String n,int x,int y,int z){events.add(List.of("record",n,x,y,z));}
        public void a(int x,int y,int z,ow e){events.add(List.of("tile",x,y,z));}
        public void a(gs p,int event,int x,int y,int z,int data){events.add(List.of("level",p==player,event,x,y,z,data));}
    }
    static void workers()throws Exception{long end=System.nanoTime()+10_000_000_000L;for(;;){boolean found=false;for(Thread t:Thread.getAllStackTraces().keySet())if(t.getClass().getName().equals("vk")||t.getClass().getName().equals("vj")){found=true;t.join(100);}if(!found&&!(Boolean)get(get(writer,xi.class,"d"),cj.class,"a"))return;need(System.nanoTime()<end,"workers");Thread.sleep(1);}}
    static void bootstrap()throws Exception{app=new kq(null,null,null,854,480,false,null);app.k=new gr("DoorComponent","-");put(app,net.minecraft.client.Minecraft.class,"Z",directory.toFile());writer=new xi(app.k,directory.toFile());app.I=writer;ep.f.a(new kh(app));workers();shared=(Random)get(null,Class.forName("java.lang.Math$RandomNumberGeneratorHolder"),"randomNumberGenerator");}
    static void setup(int[] p)throws Exception{lowerY=p[5]+1;fault=p[10];world=new fd(new wy(),"DoorWorld",xa.a(0),5143L);world.a(new br(8,64,8));chunk=world.c(0,0);need(chunk.getClass()==lm.class&&world.w().getClass()==ok.class,"canonical World and Chunk");
        Arrays.fill(chunk.b,(byte)0);Arrays.fill(chunk.e.a,(byte)0);Arrays.fill(chunk.f.a,(byte)0);Arrays.fill(chunk.g.a,(byte)0);Arrays.fill(chunk.h,(byte)0);
        for(int x=0;x<16;++x)for(int z=0;z<16;++z)cell(x,p[5],z,1,0);
        int block=p[2]==0?64:71,other=p[2]==0?71:64;int dir=in.b((double)((Float.intBitsToFloat(p[4])+180f)*4f/360f)-.5D)&3;int dx=dir==1?-1:dir==3?1:0,dz=dir==0?1:dir==2?-1:0;
        switch(p[6]){case 1:cell(8,p[5],8,0,0);break;case 2:cell(8,lowerY,8,1,0);break;case 3:cell(8,lowerY+1,8,1,0);break;case 4:cell(8,lowerY,8,31,0);break;case 5:cell(8,lowerY+1,8,31,0);break;
            case 6:cell(8+dx,lowerY,8+dz,1,0);cell(8+dx,lowerY+1,8+dz,1,0);break;
            case 7:case 9:cell(8-dx,lowerY,8-dz,block,0);cell(8-dx,lowerY+1,8-dz,block,8);if(p[6]!=9)break;
            case 8:cell(8+dx,lowerY,8+dz,block,0);cell(8+dx,lowerY+1,8+dz,block,8);break;
            case 10:cell(8-dx,lowerY,8-dz,other,0);cell(8-dx,lowerY+1,8-dz,other,8);break;
            case 11:cell(8-dx,lowerY+1,8-dz,block,8);break;case 0:break;default:throw new AssertionError("layout");}
        chunk.i=128;for(int x=0;x<16;++x)for(int z=0;z<16;++z){int height=0;for(int y=127;y>=0;--y)if(id(x,y,z)==1){height=y+1;break;}chunk.h[(z<<4)|x]=(byte)height;chunk.i=Math.min(chunk.i,height);for(int y=height;y<128;++y){int i=index(x,y,z);chunk.f.a[i>>1]|=(byte)(15<<((i&1)*4));}}
        player=new dc(app,world,app.k,0);app.f=world;app.h=player;app.i=player;player.e(8.5,65.5,6.5);player.aS=Float.intBitsToFloat(p[4]);need(world.b(player),"genuine published Player");inventory=player.c;Arrays.fill(inventory.a,null);Arrays.fill(inventory.b,null);inventory.c=0;inventory.e=false;stack=new iz(p[2]==0?gm.at:gm.az,p[7],0);inventory.a[0]=stack;
        light=(List<?>)get(world,fd.class,"C");light.clear();((TreeSet<?>)get(world,fd.class,"E")).clear();((Set<?>)get(world,fd.class,"F")).clear();
        ((Map<?,?>)get(writer,xi.class,"a")).clear();((Map<?,?>)get(writer,xi.class,"b")).clear();put(writer,xi.class,"c",false);
        itemRandom=(Random)get(null,gm.class,"b");itemRandom.setSeed(37);player.bs.setSeed(38);world.r.setSeed(2468);shared.setSeed(0);world.o=p[9]!=0;world.B=p[8]!=0;chunk.o=false;events.clear();world.a(new Observer());}
    @SuppressWarnings("removal")static final class Guard extends SecurityManager{public void checkPermission(Permission p){}public void checkConnect(String h,int p){++network;throw new SecurityException("network");}public void checkListen(int p){++network;throw new SecurityException("listen");}public void checkLink(String n){++nativeLinks;throw new SecurityException("native");}public void checkExec(String n){++execs;throw new SecurityException("exec");}public void checkWrite(String p){if(!Path.of(p).toAbsolutePath().normalize().startsWith(directory)){++rejectedWrites;throw new SecurityException("outside isolated work");}}public void checkDelete(String p){checkWrite(p);}}
    static void bind(Path names)throws Exception{for(String name:Files.readAllLines(names,StandardCharsets.US_ASCII)){Class<?> c=Class.forName(name.replace('/','.'),false,DoorObservation.class.getClassLoader());need(Path.of(c.getProtectionDomain().getCodeSource().getLocation().toURI()).toRealPath().equals(archive),"original origin "+name);byte[] b;try(InputStream in=c.getResourceAsStream("/"+name+".class")){need(in!=null,"class resource");b=in.readAllBytes();}System.out.println("CLASS "+name+" "+b.length+" "+sha(b));}}
    @SuppressWarnings("removal")public static void main(String[] args)throws Exception{need(args.length==4,"archive work profiles classes");archive=Path.of(args[0]).toRealPath();directory=Path.of(args[1]).toRealPath();System.setSecurityManager(new Guard());bind(Path.of(args[3]));int count=0,calls=0;try{bootstrap();for(String line:Files.readAllLines(Path.of(args[2]),StandardCharsets.US_ASCII)){int[] p=Arrays.stream(line.split(" ")).mapToInt(Integer::parseInt).toArray();need(p.length==12&&p[0]==count,"ordered profile");setup(p);for(int step=0;step<p[11];++step){Object before=state();Boolean result=null;String exception="NONE",message=null;List<String>frames=new ArrayList<>();boolean returned=false;active=calls;try{fd w=fault==1?null:world;gs actor=fault==2?null:player;if(p[1]==1)result=stack.a(actor,w,8,p[5],8,p[3]);else result=((hu)(p[2]==0?gm.at:gm.az)).a(fault==3?null:stack,actor,w,8,p[5],8,p[3]);returned=true;}catch(Throwable failure){exception=failure.getClass().getName().replace('.','/');message=failure.getMessage();for(StackTraceElement f:failure.getStackTrace()){if(f.getClassName().equals("DoorObservation")&&f.getMethodName().equals("main"))break;frames.add(f.getClassName()+"."+f.getMethodName());}}finally{active=-1;}
            List<Integer>input=new ArrayList<>();for(int v:p)input.add(v);System.out.println("DOOR "+ConstructorJson.json(map("schema","DOOR_RAW_V1","call",calls,"case",count,"step",step,"input",input,"returned",returned,"result",result,"exception",exception,"exception_message",message,"exception_frames",frames,"before",before,"after",state())));++calls;}++count;player=null;world=null;chunk=null;if(count%4==0)System.gc();}need(network==0&&nativeLinks==0&&rejectedWrites==0&&execs==0,"effect guards");System.out.println("DOOR_COMPLETE cases="+count+" calls="+calls+" network=0 native=0 rejected_writes=0 exec=0 ticks=0 GUI=0");}finally{if(writer!=null)workers();if(app!=null){app.J=false;for(Thread t:Thread.getAllStackTraces().keySet())if(t.getName().equals("Timer hack thread")){t.interrupt();t.join(2000);need(!t.isAlive(),"Timer retirement");}}}}
}
