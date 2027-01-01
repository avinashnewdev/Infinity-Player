#include "AudioPcmRingBuffer.h"

#include <QCoreApplication>
#include <QByteArray>
#include <iostream>

int main(int argc,char **argv){
 QCoreApplication app(argc,argv);
 AudioPcmRingBuffer ring(64*1024);
 const QByteArray first("PCM-AUDIO-FRAME-ONE");
 ring.enqueue(first.constData(),first.size());
 QByteArray read(first.size()+16,Qt::Uninitialized);
 const qint64 readCount=ring.read(read.data(),read.size());
 if(readCount!=first.size()||read.first(first.size())!=first){
  std::cerr<<"Audio ring buffer did not preserve partial sequential PCM reads\n";
  return 1;
 }
 QByteArray oversized(70*1024,'x');
 ring.enqueue(oversized.constData(),oversized.size());
 QByteArray tail(64*1024,Qt::Uninitialized);
 const qint64 tailCount=ring.read(tail.data(),tail.size());
 if(tailCount!=tail.size()||tail!=QByteArray(64*1024,'x')){
  std::cerr<<"Audio ring buffer overflow did not retain the newest bounded PCM data\n";
  return 1;
 }
 if(ring.read(tail.data(),tail.size())!=0){
  std::cerr<<"Audio ring buffer returned bytes after it was drained\n";
  return 1;
 }
 std::cout<<"Audio PCM ring buffer tests passed\n";
 return 0;
}
