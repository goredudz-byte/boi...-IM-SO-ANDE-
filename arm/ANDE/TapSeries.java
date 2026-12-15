package org.ande.desktop;
// Hold the first two taps briefly so the exit gesture never clicks through.
final class TapSeries {
 static final int GAP=275;
 int count;
 long last;
 boolean add(long t){
  if(t-last>GAP||t<last)count=0;
  last=t;
  return ++count>=3;
 }
 void clear(){count=0;}
}
