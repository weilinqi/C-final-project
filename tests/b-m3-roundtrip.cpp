#include "fileio.h"
#include "service_query.h"
#include "service_stat.h"
#include <filesystem>
#include <iostream>
#include <cmath>
#include <stdexcept>
namespace fs=std::filesystem;
int checks=0;
void need(bool ok,const char* label){++checks;if(!ok)throw std::runtime_error(label);std::cout<<"PASS "<<label<<'\n';}
void same(const ExamList& e,const StudentList& s,const ExamList& f,const StudentList& t){
 need(e.size()==f.size()&&s.size()==t.size(),"list sizes roundtrip");
 for(auto a=e.head();a;a=a->next){auto b=f.find(a->id);need(b&&a->name==b->name&&a->date==b->date,"exam identity text date");for(int i=0;i<9;++i)need(a->fullScore[i]==b->fullScore[i]&&a->included[i]==b->included[i],"exam configuration");}
 auto order=t.head();
 for(auto a=s.head();a;a=a->next){auto b=t.find(a->id);need(order&&order->id==a->id,"saved sort order");order=order->next;need(b&&a->name==b->name&&a->className==b->className&&a->scores.size()==b->scores.size(),"student identity text records");for(auto r=a->scores.head();r;r=r->next){auto q=b->scores.find(r->examId);need(q!=nullptr,"score reference");double sum=0;for(int i=0;i<9;++i){need(r->score[i]==q->score[i]&&r->hasScore[i]==q->hasScore[i],"score value flag");if(q->hasScore[i]&&f.find(q->examId)->included[i])sum+=q->score[i];}need(std::fabs(q->total-sum)<1e-7,"total recalculated");}}
}
int main(int argc,char** argv){try{
 if(argc!=3)return 2;fs::path root=argv[1],out=argv[2];fs::create_directories(out);if(!fs::is_empty(out))throw std::runtime_error("output must be empty");
 ExamList e;StudentList s;LoadReport r;
 need(fileio::loadAll((root/"tests/b-m3-data").string(),e,s,r)==Result::Ok,"load M3 demo");
 need(r.examCount==5&&r.studentCount==10&&r.scoreCount==22&&r.skippedCount==0,"demo counts 5/10/22/0");
 need(query::addStudent(s,"0099","A & <B> \"Q\" 'R'","ClassX")==Result::Ok,"add student special text");
 need(query::updateStudent(s,"0099","Updated & <X>","ClassY")==Result::Ok,"update student");
 double full[9],score[9];bool inc[9],has[9];for(int i=0;i<9;++i){full[i]=100;score[i]=60;inc[i]=has[i]=true;}score[0]=60.25;
 need(query::addExam(e,"NEW","New exam","2028-02-29",full,inc)==Result::Ok,"add leap-date exam");
 need(query::addScore(s,e,"0099","NEW",score,has)==Result::Ok,"add decimal scores");
 need(query::updateScore(s,e,"0099","NEW",1,0,true)==Result::Ok,"zero score");
 need(query::updateScore(s,e,"0099","NEW",2,0,false)==Result::Ok,"change to absent");
 need(query::removeExam(e,s,"NEW")!=Result::Ok,"refuse delete referenced exam");
 full[0]=90;need(query::updateExam(e,s,"NEW","x","2028-02-29",full,inc)!=Result::Ok,"refuse shrink referenced exam");
 full[0]=150;need(query::updateExam(e,s,"NEW","Renamed","2028-03-01",full,inc)==Result::Ok,"increase full score and rename");
 inc[8]=false;full[8]=0;need(query::updateExam(e,s,"NEW","x","2028-03-01",full,inc)!=Result::Ok,"refuse configuration change with scores");inc[8]=true;full[8]=100;
 need(query::addExam(e,"FREE","No scores","2028-03-02",full,inc)==Result::Ok,"add empty exam");inc[8]=false;full[8]=0;
 need(query::updateExam(e,s,"FREE","Config changed","2028-03-03",full,inc)==Result::Ok,"change empty exam configuration");
 need(query::addStudent(s,"0098","DeleteMe","ClassY")==Result::Ok,"add deletion fixture");need(query::addScore(s,e,"0098","NEW",score,has)==Result::Ok,"add nested score");need(query::removeStudent(s,"0098")==Result::Ok&&!s.find("0098"),"delete student and score chain");
 need(query::addScore(s,e,"0099","E1",score,has)==Result::Ok,"add disposable score");need(query::deleteScore(s,"0099","E1")==Result::Ok,"delete score");
 need(query::sortStudentsByTotal(s,e,"E1",false)==Result::Ok,"sort by total");
 ExamStats before;stats::calcExamStats(s,e,"E1",before);
 need(fileio::saveAll(out.string(),e,s)==Result::Ok,"save modified data");ExamList f;StudentList t;
 need(fileio::loadAll(out.string(),f,t,r)==Result::Ok,"reload modified data");same(e,s,f,t);
 ExamStats after;stats::calcExamStats(t,f,"E1",after);need(before.validCount==after.validCount&&before.averageTotal==after.averageTotal,"statistics stable after reload");
 TrendPoint a[16],b[16];int n=stats::calcStudentTrend(s,e,"0001",-1,a,16),m=stats::calcStudentTrend(t,f,"0001",-1,b,16);need(n==m,"trend count stable");for(int i=0;i<n;++i)need(a[i].examId==b[i].examId&&a[i].rank==b[i].rank&&a[i].averageScore==b[i].averageScore&&a[i].rate==b[i].rate,"trend data stable");
 std::cout<<"B M3 checks "<<checks<<", failures 0\n";return 0;
 }catch(const std::exception& x){std::cerr<<"FAIL "<<x.what()<<" after "<<checks<<" checks\n";return 1;}}
