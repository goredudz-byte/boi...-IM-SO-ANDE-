package org.ande.desktop;
public class TapTest {
 static void check(boolean b){if(!b)throw new AssertionError();}
 public static void main(String[] args){
  TapSeries t=new TapSeries();
  check(!t.add(1000)&&!t.add(1180)&&t.add(1370));
  t.clear(); check(t.count==0);
  check(!t.add(1500)&&!t.add(1776)&&t.count==1);
  check(!t.add(2051)&&t.count==2);
  check(!t.add(1)&&t.count==1); t.clear();
  System.out.println("PASS triple tap, timeout, reset and clock rollback");
 }
}
