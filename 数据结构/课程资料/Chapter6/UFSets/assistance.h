#ifndef __ASSISTANCE_H__				// ���û�ж���__ASSISTANCE_H__
#define __ASSISTANCE_H__				// ��ô����__ASSISTANCE_H__

// ����������

// ANSI C++��׼��ͷ�ļ�
#include <string>					// ��׼������
#include <iostream>					// ��׼������
#include <limits>					// ����
#include <cmath>					// ���ݺ���
#include <fstream>					// �ļ��������
#include <cctype>					// �ַ�����
#include <ctime>       				// ���ں�ʱ�亯��
#include <cstdlib>					// ��׼��
#include <cstdio>       			// ��׼�������
#include <iomanip>					// �����������ʽ����	
#include <cstdarg> 					// ֧�ֱ䳤��������	
#include <cassert>					// ֧�ֶ���
#include <cstring>
using namespace std;				// ��׼������������ռ�std��

// �Զ�������
enum Status {SUCCESS, FAIL, UNDER_FLOW, OVER_FLOW,RANGE_ERROR, DUPLICATE_ERROR,
	NOT_PRESENT, ENTRY_INSERTED, ENTRY_FOUND, VISITED, UNVISITED};

// �궨��
#define DEFAULT_SIZE 1000			// ȱʡԪ�ظ���
#define DEFAULT_INFINITY 1000000	// ȱʡ�����


// ʵ�ú�������
char GetChar(istream &inStream = cin); // ��������inStream�������ո��Ʊ�����ȡһ�ַ�
bool UserSaysYes();		// ���û��϶��ش�(yes)ʱ, ����true, �û��񶨻ش�(no)ʱ,����false
void SetRandSeed();		// ���õ�ǰʱ��Ϊ���������
int GetRand(int n);		// ����0 ~ n-1֮��������
int GetRand();			// ���������
int GetPoissionRand(double expectValue);// ��������ֵΪexpectValue��������� 
template <class ElemType >
void Swap(ElemType &e1, ElemType &e2);	// ����e1, e2ֵ֮
template<class ElemType>
void Display(ElemType elem[], int n);	// ��ʾ����elem�ĸ�����Ԫ��ֵ
template <class ElemType>
void Write(const ElemType &e);			// ��ʾ����Ԫ��

// ʵ����
class Timer;			// ��ʱ����Timer
class Error;			// ͨ���쳣��

char GetChar(istream &inStream)
// �����������������inStream�������ո��Ʊ�����ȡһ�ַ�
{
	char ch;								// ��ʱ����
	while ((ch = (inStream).peek()) != EOF	// �ļ�������(peek()�������������н���1
											// �ַ�,���ĵ�ǰλ�ò���)
		&& ((ch = (inStream).get()) == ' '	// �ո�(get()�������������н���1�ַ�,��
											// �ĵ�ǰλ�������1��λ��)
		|| ch == '\t'));					// �Ʊ���
	
	return ch;								// �����ַ�
}

bool UserSaysYes()
// �������: ���û��϶��ش�(yes)ʱ, ����true, �û��񶨻ش�(no)ʱ,����false
{
	char ch;							// �û��ش��ַ�
	bool initialResponse = true;		// ��ʼ�ش�

	do
	{	// ѭ��ֱ���û�����ǡ���Ļش�Ϊֹ
		if (initialResponse)
		{	// ��ʼ�ش�
			cout << "(y, n)?"; 
		}
		else
		{	// �ǳ�ʼ�ش�
			cout << "��y��n�ش�:";
		}
		
		while ((ch = GetChar()) == '\n');	// �����ո�,�Ʊ��������з���ȡһ�ַ�
		initialResponse = false;
	} while (ch != 'y' && ch != 'Y' && ch != 'n' && ch != 'N');
	while (GetChar() != '\n');		// ������ǰ�к�����ַ�
	
	if (ch == 'y' || ch == 'Y') return true;
	else return false;
}

// ��ʱ����Timer
class Timer
{
private:
// ���ݳ�Ա
	clock_t startTime;

public:
//  ��������
	Timer();				// ���캯��
	~Timer(void) {};		// ��������	
	double ElapsedTime();	// �����ѹ���ʱ��
	void Reset();			// ���ÿ�ʼʱ��
};

// ��ʱ����Timer��ʵ�ֲ���
Timer::Timer()							
// ����������ɵ�ǰʱ����Ϊ��ʼʱ�乹�����
{	 
	startTime = clock();
}

double Timer::ElapsedTime()
// ������������ش�Timer�������������һ�ε���reset()����ʹ�õ�CPUʱ��
{
	clock_t endTime = clock();
	return (double)(endTime - startTime) / (double)CLOCKS_PER_SEC;
}

void Timer::Reset()
// ������������ÿ�ʼʱ��
{
	startTime = clock();
}

// ͨ���쳣��                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    
#define MAX_ERROR_MESSAGE_LEN 100
class Error
{
private:
// ���ݳ�Ա
	char message[MAX_ERROR_MESSAGE_LEN];// �쳣��Ϣ

public:
//  ��������
	Error(char mes[] = "һ�����쳣!");	// ���캯��
	~Error(void) {};					// ��������
	void Show() const;					// ��ʾ�쳣��Ϣ
};

// ͨ���쳣���ʵ�ֲ���
Error::Error(char *mes)
// �����������mes����ͨ���쳣����
{
	strcpy(message, mes);				// �����쳣��Ϣ
}

void Error::Show()const
// �����������ʾ�쳣��Ϣ
{
	cout << message << endl;			// ��ʾ�쳣��Ϣ	
}

void SetRandSeed()
// ������������õ�ǰʱ��Ϊ���������
{ 
	srand((unsigned)time(NULL)); 
}

int GetRand(int n)
// �������������0 ~ n-1֮��������
{ 
	return rand() % (n); 
}

int GetRand()
// ������������������
{ 
	return rand(); 
}

int GetPoissionRand(double expectValue)
// �����������������ֵΪexpectValue��������� 
{
	double x = rand() / (double)(RAND_MAX + 1);	// x���ȷֲ���[0, 1)
	int k = 0;
	double p = exp(-expectValue);			// pkΪ���ɷֲ�ֵ
	double s = 0;							// sk�������p0+p1+...+pk-1

	while (s <= x)
	{	// ��sk <= xʱѭ��, ѭ��������sk-1 <= x < sk
		s += p;								// ���
		k++;
		p = p * expectValue / k;			// ����һ��pk
	}
	return k - 1;							// k-1��ֵ������ϣֵΪexpectValue�Ĳ��ɷֲ�
}

template <class ElemType >
void Swap(ElemType &e1, ElemType &e2)
// �������: ����e1, e2ֵ֮
{
	ElemType temp;		// ��ʱ����
	// ѭ����ֵʵ�ֽ���e1, e2
	temp = e1;	e1 = e2;  e2 = temp;
}

template<class ElemType>
void Display(ElemType elem[], int n)
// �������: ��ʾ����elem�ĸ�����Ԫ��ֵ
{
	for (int i = 0; i < n; i++)
	{	// ��ʾ����elem
		cout << elem[i] << "  ";
	}
	cout << endl; 
}

template <class ElemType>
void Write(const ElemType &e)
// �������: ��ʾ����Ԫ��
{
    cout << e << "  ";
}

#endif
